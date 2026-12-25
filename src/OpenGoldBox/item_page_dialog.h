#ifndef OPENGOLDBOX_ITEM_PAGE_DIALOG_H
#define OPENGOLDBOX_ITEM_PAGE_DIALOG_H
#include "opengold/rules.h"
#include "opengold/vga_host.h"
#include <string>

namespace godot
{
class Node;
class String;
} // namespace godot

namespace presentation
{
// An item its bearer may read in a fight, and what it shows: one of Treasures'
// maps or lucky papers.
struct ReadableItem
{
    opengold::rules::EntityId bearer{};
    std::string name;
    std::uint64_t inventory_id{};
    opengold::por::ItemPage page;
};

// Shows the page in the view's %ItemPage window (item_page.tscn): a map, or
// what a lucky paper says by the crystals held.
void show_item_page(godot::Node &view, const opengold::por::ItemPage &page,
                    const godot::String &item);
} // namespace presentation
#endif
