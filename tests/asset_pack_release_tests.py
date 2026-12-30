"""Checks of tools/asset_packs.py upload and publish against a stand-in for GitHub."""
import base64
from hashlib import sha256
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import asset_packs  # noqa: E402


class FakeGitHub:
    """Holds releases as `gh release` would show them."""

    def __init__(self):
        self.releases = {}

    def add(self, tag, files, draft):
        self.releases[tag] = {"isDraft": draft, "assets": []}
        for name, content in files.items():
            self.store(tag, name, content)

    def store(self, tag, name, content):
        assets = [a for a in self.releases[tag]["assets"] if a["name"] != name]
        assets.append({"name": name, "size": len(content),
                       "digest": "sha256:" + sha256(content).hexdigest()})
        self.releases[tag]["assets"] = assets

    def __call__(self, action, tag, *args):
        paths = [a for a in args if isinstance(a, Path)]
        if action == "create":
            self.add(tag, {p.name: p.read_bytes() for p in paths}, "--draft" in args)
        elif action == "upload":
            for path in paths:
                self.store(tag, path.name, path.read_bytes())
        elif action == "edit":
            self.releases[tag]["isDraft"] = "--draft=false" not in args
        return json.dumps(self.releases[tag]).encode()


def entry(pack_id, tag, content):
    return {"format": "opengold-asset-pack-v1", "id": pack_id, "version": "1.0.0", "tag": tag,
            "name": pack_id, "author": "Team", "license": "MPL-2.0", "source": "Fixture",
            "description": "Example", "games": ["POOLRAD"], "bytes": len(content),
            "sha256": sha256(content).hexdigest()}


class ReleaseTests(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.out = Path(folder.name)
        self.github = FakeGitHub()
        self.sign = mock.Mock(return_value=b"signed catalog")
        for name, stand_in in (("gh", self.github), ("sign", self.sign)):
            patch = mock.patch.object(asset_packs, name, stand_in)
            patch.start()
            self.addCleanup(patch.stop)
        self.kept = entry("walls", "packs-001", b"walls")
        self.new = entry("misc", "packs-002", b"misc")
        self.github.add("packs-001", {"walls-1.0.0.zip": b"walls"}, draft=False)
        (self.out / "misc-1.0.0.zip").write_bytes(b"misc")

    def asset_names(self, tag):
        return {a["name"] for a in self.github.releases[tag]["assets"]}

    def refuse_to_publish(self, entries, message):
        with self.assertRaisesRegex(ValueError, message):
            asset_packs.publish(entries, Path("key"), "packs-002")
        self.sign.assert_not_called()

    def test_upload_leaves_an_unsigned_draft(self):
        asset_packs.upload([self.new], self.out, "packs-002")
        self.assertTrue(self.github.releases["packs-002"]["isDraft"])
        self.assertEqual(self.asset_names("packs-002"), {"misc-1.0.0.zip"})
        self.sign.assert_not_called()

    def test_upload_refuses_a_changed_zip_or_another_release(self):
        with self.assertRaisesRegex(ValueError, "built for release"):
            asset_packs.upload([self.new], self.out, "packs-003")
        (self.out / "misc-1.0.0.zip").write_bytes(b"MISC")
        with self.assertRaisesRegex(ValueError, "does not match"):
            asset_packs.upload([self.new], self.out, "packs-002")
        self.assertEqual(set(self.github.releases), {"packs-001"})

    def test_publish_needs_no_local_zip(self):
        asset_packs.upload([self.new], self.out, "packs-002")
        (self.out / "misc-1.0.0.zip").unlink()
        asset_packs.publish([self.kept, self.new], Path("key"), "packs-002")
        self.assertFalse(self.github.releases["packs-002"]["isDraft"])
        self.assertEqual(self.asset_names("packs-002"), {"misc-1.0.0.zip", "catalog-v1.json"})
        self.sign.assert_called_once_with([self.kept, self.new], Path("key"))

    def test_publish_can_resume_a_failed_run(self):
        self.github.add("packs-002", {"misc-1.0.0.zip": b"misc", "catalog-v1.json": b"old"},
                        draft=True)
        asset_packs.publish([self.kept, self.new], Path("key"), "packs-002")
        self.assertFalse(self.github.releases["packs-002"]["isDraft"])

    def test_publish_refuses_before_signing(self):
        self.github.add("packs-002", {"misc-1.0.0.zip": b"MISC"}, draft=True)
        self.refuse_to_publish([self.kept, self.new], "missing or different")
        self.github.add("packs-002", {"misc-1.0.0.zip": b"misc"}, draft=True)
        self.refuse_to_publish([self.kept], "No catalog entry for misc-1.0.0.zip")
        self.refuse_to_publish([self.kept, self.new, self.new], "Duplicate")
        self.github.add("packs-002", {"misc-1.0.0.zip": b"misc"}, draft=False)
        self.refuse_to_publish([self.kept, self.new], "already published")

    def test_a_tag_cannot_be_an_option(self):
        with self.assertRaisesRegex(ValueError, "Invalid release tag"):
            asset_packs.publish([self.kept], Path("key"), "--latest")

    def test_publishing_loads_no_third_party_code(self):
        self.assertNotIn("PIL", sys.modules)


@unittest.skipUnless(shutil.which("openssl"), "OpenSSL is not on PATH")
class SignatureTests(unittest.TestCase):
    def test_signature_covers_the_payload(self):
        with tempfile.TemporaryDirectory() as name:
            folder = Path(name)
            key, public, signature = folder / "key", folder / "public", folder / "signature"
            subprocess.run(["openssl", "genrsa", "-out", key, "2048"],
                           check=True, capture_output=True)
            subprocess.run(["openssl", "rsa", "-in", key, "-pubout", "-out", public],
                           check=True, capture_output=True)
            envelope = json.loads(asset_packs.sign([entry("misc", "packs-002", b"misc")], key))
            signature.write_bytes(base64.b64decode(envelope["signature"]))
            subprocess.run(["openssl", "dgst", "-sha256", "-verify", public,
                            "-signature", signature],
                           input=base64.b64decode(envelope["payload"]),
                           check=True, capture_output=True)


if __name__ == "__main__":
    unittest.main()
