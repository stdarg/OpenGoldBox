#include "combat_session_impl.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <utility>

// The Session's checkpoint (combat_session_impl.h; docs/CAMPAIGN-GUIDE.md): save()
// writes the fight and restored() reads one back.

namespace opengold::original::detail
{

namespace
{
constexpr std::string_view linked_scroll_checkpoint_format = "OGORIGINALCOMBAT 40";
constexpr std::string_view buck_terrain_checkpoint_format = "OGORIGINALCOMBAT 34";
// Around any other layout: the targets chosen for spells yet to go off.
constexpr std::string_view chosen_aim_checkpoint_format = "OGORIGINALCOMBAT 41";
// Older builds read log arguments by name, so an extra argument they do not
// reference preserves the dice text without changing the checkpoint layout.
constexpr std::string_view log_detail_argument = "@detail";
} // namespace

std::string Session::save() const
{
    auto checkpoint = save_without_chosen_aims();
    const auto planned = [](const Fighter &f)
    {
        return f.planning_cast || (f.pending_spell && f.chosen_aim);
    };
    const auto count = std::ranges::count_if(fighters_, planned);
    if (count == 0)
    {
        return checkpoint;
    }
    Writer out;
    out(std::string(chosen_aim_checkpoint_format), checkpoint, count);
    for (const auto &f : fighters_)
    {
        if (!planned(f))
        {
            continue;
        }
        const auto aim = f.planning_cast ? SpellAim{} : *f.chosen_aim;
        out(f.id, f.planning_cast, aim.cell.x, aim.cell.y, aim.blast_delay, aim.targets.size());
        for (const auto id : aim.targets)
        {
            out(id);
        }
    }
    return out.text();
}

void Session::restore_chosen_aims(Reader &in)
{
    const auto count = in.as<std::size_t>();
    if (!count || count > fighters_.size())
    {
        invalid_checkpoint();
    }
    for (std::size_t i = 0; i < count; ++i)
    {
        auto *caster = find(in.as<EntityId>());
        const bool planning = in.as<bool>();
        SpellAim aim{{in.as<int>(), in.as<int>()}, {}, in.as<int>()};
        const auto targets = in.as<std::size_t>();
        if (!caster || targets > 8 || (planning ? !caster->aiming : !caster->pending_spell) ||
            (!planning && !board_->contains(aim.cell)))
        {
            invalid_checkpoint();
        }
        for (std::size_t n = 0; n < targets; ++n)
        {
            aim.targets.push_back(in.as<EntityId>());
            if (!find(aim.targets.back()))
            {
                invalid_checkpoint();
            }
        }
        caster->planning_cast = planning;
        if (!planning)
        {
            caster->chosen_aim = std::move(aim);
        }
    }
    if (!in.finished())
    {
        invalid_checkpoint();
    }
}

std::string Session::save_without_chosen_aims() const
{
    Writer out;
    const bool dark_queen = game_ == GoldBoxGame::dark_queen_of_krynn;
    const bool native_calendar = dark_queen || game_ == GoldBoxGame::death_knights_of_krynn;
    const auto format =
        !board_->buck_terrain.empty() ? buck_terrain_checkpoint_format
        : move_origin_
            ? (dark_queen ? moving_dark_queen_checkpoint_format : moving_checkpoint_format)
            : (dark_queen ? dark_queen_checkpoint_format : checkpoint_format);
    const auto destroyed = std::ranges::count(fighters_, true, &Fighter::equipment_destroyed);
    if (destroyed)
    {
        out(std::string(destroyed_equipment_checkpoint_format));
    }
    if (!summoning_ground_.empty())
    {
        out(std::string(dark_queen ? summoning_dark_queen_checkpoint_format
                                   : summoning_checkpoint_format));
    }
    out(std::string(format), board_->width, board_->height);
    if (native_calendar)
    {
        out(starting_time_minutes_);
    }
    if (dark_queen)
    {
        out(underwater_);
    }
    for (const auto tile : board_->terrain)
    {
        out(static_cast<unsigned>(tile));
    }
    out(board_->plants.size());
    for (const bool plant : board_->plants)
    {
        out(plant);
    }
    out(board_->blocking.size());
    for (std::size_t n = 0; n < board_->blocking.size(); ++n)
    {
        out(static_cast<unsigned>(board_->clearance[n]),
            static_cast<unsigned>(board_->blocking[n]));
    }
    out(board_->move_cost.size());
    for (const auto cost : board_->move_cost)
    {
        out(static_cast<unsigned>(cost));
    }
    out(random_.value, round_, revision_, actor_, static_cast<unsigned>(outcome_),
        morale_threshold_, outdoors_, escape_ends_fight_, escape_side_.value_or(4), party_facing_,
        party_move_modifier_, crystals_, crystal_.value_or(3), hostile_hit_points_percent_,
        turning_tries_, turning_penalty_, fight_end_round_, round_limit_reached_,
        romance_.has_value());
    if (romance_)
    {
        out(romance_->member, romance_->npc, romance_->member_love, romance_->npc_love, lover_,
            beloved_);
    }
    out(clouds_.size());
    for (const auto &cloud : clouds_)
    {
        out(cloud.caster, cloud.index, cloud.corner.x, cloud.corner.y,
            static_cast<unsigned>(cloud.kind));
        for (const bool covers : cloud.covers)
        {
            out(covers);
        }
    }
    out(blasts_.size());
    for (const auto &blast : blasts_)
    {
        out(blast.caster, blast.index, blast.cell.x, blast.cell.y, blast.level);
    }
    out(turn_order_.size());
    for (const auto id : turn_order_)
    {
        out(id);
    }
    out(fighters_.size());
    for (const auto &f : fighters_)
    {
        const auto source_item =
            std::ranges::find(f.numbers.items, f.using_item, &UsableItem::ordinal);
        const bool charged = source_item != f.numbers.items.end() && !source_item->scroll;
        const auto saved_spell = [&](int number)
        {
            return kit() ? kit_saved_spell(number, charged, true) : number;
        };
        out(f.id, f.name, f.definition, static_cast<unsigned>(f.side), f.cell.x, f.cell.y,
            f.footprint.width, f.footprint.height, f.facing_left, f.numbers.encode(), f.hit_points,
            static_cast<unsigned>(f.condition), f.overkill, f.initiative, f.half_moves,
            f.attacks_left[0], f.attacks_left[1], f.surprised, f.attack_phase, f.sweep_budget,
            f.direction, f.flank_count, f.flank_spread, f.guarding, f.fleeing, f.turned,
            f.tried_turning, f.turn_attempts, f.cast_allowed, saved_spell(f.pending_spell),
            saved_spell(f.aiming), f.picks_left, f.blast_delay, static_cast<unsigned>(f.own_side),
            f.item_use_allowed, f.using_item, f.stance, f.lock, f.arrival_round,
            f.before_animation ? f.before_animation->encode() : std::string(), f.picked.size());
        for (const auto id : f.picked)
        {
            out(id);
        }
        out(f.shot_item, f.item_ids.size());
        for (const auto &[ordinal, id] : f.item_ids)
        {
            out(ordinal, id);
        }
        out(f.record ? encode_fight_record(*f.record) : std::string(), f.weighs_unreadied,
            f.readied_changed, f.held.size());
        for (const auto &held : f.held)
        {
            const auto &item = held.carried.item;
            out(por::original_item_key(item), item.readied_raw, item.stack_size, held.inventory_id,
                held.name, held.start_count, held.gone, held.readied_order, held.conjured);
        }
        out(f.worked_from.size());
        for (const int at : f.worked_from)
        {
            out(at);
        }
    }
    out(log_->size());
    for (const auto &entry : *log_)
    {
        const bool has_detail = !entry.message.detail.empty();
        out(entry.message.source, entry.message.arguments.size() + has_detail);
        for (const auto &argument : entry.message.arguments)
        {
            out(argument.name, argument.value, argument.translate);
        }
        if (has_detail)
        {
            out(std::string(log_detail_argument), entry.message.detail, false);
        }
    }
    // The Buck Rogers games' own state follows; no other game's fight has it.
    if (buck_rogers())
    {
        write_ground(out);
    }
    out(allies_attacked_, woken_by_win_.size());
    for (const auto &[id, overkill] : woken_by_win_)
    {
        out(id, overkill);
    }
    if (!board_->buck_terrain.empty())
    {
        out(std::string("BUCKTERRAIN1"), static_cast<unsigned>(board_->buck_first_tile),
            board_->buck_terrain.size());
        for (const auto kind : board_->buck_terrain)
        {
            out(static_cast<unsigned>(kind));
        }
    }
    if (move_origin_)
    {
        out(move_origin_->cell.x, move_origin_->cell.y, move_origin_->half_moves,
            move_origin_->direction, move_origin_->facing_left);
    }
    if (!summoning_ground_.empty())
    {
        std::string mask;
        for (const bool eligible : summoning_ground_)
        {
            mask.push_back(eligible ? '1' : '0');
        }
        out(mask);
    }
    if (destroyed)
    {
        out(destroyed);
        for (const auto &fighter : fighters_)
        {
            if (fighter.equipment_destroyed)
            {
                out(fighter.id);
            }
        }
    }
    unsigned bundles = 0;
    for (const auto &f : fighters_)
    {
        bundles += static_cast<unsigned>(std::ranges::count_if(f.held, &Held::was_bundle));
    }
    if (bundles)
    {
        Writer linked;
        linked(std::string(linked_scroll_checkpoint_format), out.text(), bundles);
        for (const auto &f : fighters_)
        {
            for (std::size_t n = 0; n < f.held.size(); ++n)
            {
                const auto &held = f.held[n];
                if (!held.was_bundle())
                {
                    continue;
                }
                linked(f.id, n, held.reveals_all, held.reveals_cleric, held.linked_scrolls.size());
                for (const auto &child : held.linked_scrolls)
                {
                    const auto &row = child.carried.item;
                    linked(por::original_item_key(row), row.readied_raw, row.stack_size,
                           child.name);
                }
                linked(held.spells_read.size());
                for (auto spell : held.spells_read)
                {
                    linked(spell);
                }
            }
        }
        return linked.text();
    }
    return out.text();
}

namespace
{
// A fighter's record and held items as a checkpoint keeps them, their types
// from the game's.
void read_gear(Reader &in, Fighter &f, const Content &content)
{
    if (const auto record = in.text(); !record.empty())
    {
        f.record = decode_fight_record(record);
        if (!f.record)
        {
            invalid_checkpoint();
        }
    }
    f.weighs_unreadied = in.as<bool>();
    f.readied_changed = in.as<bool>();
    const auto count = in.as<std::size_t>();
    if (count > 255)
    {
        invalid_checkpoint();
    }
    for (std::size_t n = 0; n < count; ++n)
    {
        auto item = por::item_of_original_key(in.text());
        if (!item || item->type >= content.item_types.size())
        {
            invalid_checkpoint();
        }
        Held held{{*item, content.item_types[item->type]}};
        auto &raw = held.carried.item;
        raw.readied_raw = in.as<std::uint8_t>();
        raw.stack_size = in.as<std::uint8_t>();
        raw.raw[52] = raw.readied_raw;
        raw.raw[57] = raw.stack_size;
        held.inventory_id = in.as<std::uint64_t>();
        held.name = in.text();
        held.start_count = in.as<int>();
        held.gone = in.as<bool>();
        held.readied_order = in.as<int>();
        held.conjured = in.as<bool>();
        f.held.push_back(std::move(held));
    }
    const auto worked = in.as<std::size_t>();
    for (std::size_t n = 0; n < worked; ++n)
    {
        const auto at = in.as<int>();
        if (at < 0 || static_cast<std::size_t>(at) >= f.held.size())
        {
            invalid_checkpoint();
        }
        f.worked_from.push_back(at);
    }
}
} // namespace

std::unique_ptr<Session> Session::restored(rules::Identity identity, std::string_view checkpoint,
                                           const Content &content)
{
    Reader in(checkpoint);
    auto format = in.text();
    if (format == chosen_aim_checkpoint_format)
    {
        const auto base = in.text();
        if (Reader(base).text() == chosen_aim_checkpoint_format)
        {
            invalid_checkpoint();
        }
        auto session = restored(identity, base, content);
        session->restore_chosen_aims(in);
        return session;
    }
    if (format == linked_scroll_checkpoint_format)
    {
        const auto game = game_of(identity);
        const auto base = in.text();
        if (Reader(base).text() == linked_scroll_checkpoint_format ||
            (game != GoldBoxGame::secret_of_the_silver_blades &&
             game != GoldBoxGame::dark_queen_of_krynn && game != GoldBoxGame::unlimited_adventures))
        {
            invalid_checkpoint();
        }
        auto session = restored(identity, base, content);
        const auto count = in.as<std::size_t>();
        if (!count || count > 255 * session->fighters_.size())
        {
            invalid_checkpoint();
        }
        for (std::size_t i = 0; i < count; ++i)
        {
            auto *f = session->find(in.as<EntityId>());
            const auto n = in.as<std::size_t>();
            if (!f || n >= f->held.size() || f->held[n].was_bundle())
            {
                invalid_checkpoint();
            }
            auto &held = f->held[n];
            held.reveals_all = in.as<bool>();
            held.reveals_cleric = in.as<bool>();
            const auto children = in.as<std::size_t>();
            if (children > 255 || (children > 1 && held.carried.item.type != 73))
            {
                invalid_checkpoint();
            }
            for (std::size_t child = 0; child < children; ++child)
            {
                auto raw = por::item_of_original_key(in.text());
                if (!raw || (raw->type != 39 && raw->type != 40) ||
                    raw->type >= content.item_types.size())
                {
                    invalid_checkpoint();
                }
                raw->raw[52] = raw->readied_raw = in.as<std::uint8_t>();
                raw->raw[57] = raw->stack_size = in.as<std::uint8_t>();
                held.linked_scrolls.push_back({{*raw, content.item_types[raw->type]}, in.text()});
            }
            const auto uses = in.as<std::size_t>();
            if (uses > 3 * 255 || (!uses && !children))
            {
                invalid_checkpoint();
            }
            for (std::size_t j = 0; j < uses; ++j)
            {
                const auto spell = in.as<unsigned>();
                if (spell == 0 || spell > 127)
                {
                    invalid_checkpoint();
                }
                held.spells_read.push_back(spell);
            }
        }
        if (!in.finished())
        {
            invalid_checkpoint();
        }
        return session;
    }
    const bool lost_gear = format == destroyed_equipment_checkpoint_format;
    if (lost_gear)
    {
        format = in.text();
    }
    const bool summoning =
        format == summoning_checkpoint_format || format == summoning_dark_queen_checkpoint_format;
    if (summoning)
    {
        const auto game = game_of(identity);
        if ((format == summoning_dark_queen_checkpoint_format) !=
                (game == GoldBoxGame::dark_queen_of_krynn) ||
            (game != GoldBoxGame::dark_queen_of_krynn &&
             game != GoldBoxGame::unlimited_adventures && game != GoldBoxGame::pools_of_darkness))
        {
            throw std::runtime_error("Invalid summoning checkpoint title");
        }
        format = in.text();
        const bool compatible =
            game == GoldBoxGame::dark_queen_of_krynn
                ? format == moving_dark_queen_checkpoint_format ||
                      format == dark_queen_checkpoint_format
                : format == moving_checkpoint_format || format == checkpoint_format;
        if (!compatible)
        {
            throw std::runtime_error("Invalid wrapped summoning checkpoint");
        }
    }
    const bool buck_terrain =
        format == buck_terrain_checkpoint_format && is_buck_rogers(game_of(identity));
    const bool moving =
        format == moving_checkpoint_format || format == moving_dark_queen_checkpoint_format;
    const bool remembers_allies =
        moving || buck_terrain || format == checkpoint_format || format == dark_queen_checkpoint_format;
    const bool has_costs = remembers_allies || format == allyless_checkpoint_format ||
                           format == allyless_dark_queen_checkpoint_format;
    const bool dark_queen = format == moving_dark_queen_checkpoint_format ||
                            format == dark_queen_checkpoint_format ||
                            format == allyless_dark_queen_checkpoint_format ||
                            format == costless_dark_queen_checkpoint_format;
    if (!has_costs && format != costless_checkpoint_format &&
        format != costless_death_knights_checkpoint_format && !dark_queen)
    {
        throw std::runtime_error(std::string(rules::older_save_message));
    }
    const bool native_calendar =
        dark_queen || format == costless_death_knights_checkpoint_format ||
        ((format == moving_checkpoint_format || format == checkpoint_format ||
          format == allyless_checkpoint_format) &&
         game_of(identity) == GoldBoxGame::death_knights_of_krynn);
    // The empty session's constructor is private, which this member reaches
    // and std::make_unique cannot (R.11's exception).
    std::unique_ptr<Session> session(new Session);
    session->identity_ = std::move(identity);
    session->game_ = game_of(session->identity_);
    session->item_types_ = content.item_types;
    {
        rules::Battlefield board;
        board.width = in.as<int>();
        board.height = in.as<int>();
        if (native_calendar)
        {
            session->starting_time_minutes_ = in.as<std::uint64_t>();
        }
        if (dark_queen)
        {
            session->underwater_ = in.as<bool>();
        }
        if (board.width < 2 || board.height < 2 || board.width > 64 || board.height > 64)
        {
            invalid_checkpoint();
        }
        board.terrain.resize(static_cast<std::size_t>(board.width * board.height));
        for (auto &tile : board.terrain)
        {
            tile = in.as<rules::Terrain>();
        }
        const auto plants = in.as<std::size_t>();
        if (plants != 0 && plants != board.terrain.size())
        {
            invalid_checkpoint();
        }
        for (std::size_t n = 0; n < plants; ++n)
        {
            board.plants.push_back(in.as<bool>());
        }
        const auto heights = in.as<std::size_t>();
        if (heights != 0 && heights != board.terrain.size())
        {
            invalid_checkpoint();
        }
        for (std::size_t n = 0; n < heights; ++n)
        {
            board.clearance.push_back(static_cast<std::uint8_t>(in.as<unsigned>()));
            board.blocking.push_back(static_cast<std::uint8_t>(in.as<unsigned>()));
        }
        const auto costs = has_costs ? in.as<std::size_t>() : 0;
        if (costs != 0 && costs != board.terrain.size())
        {
            invalid_checkpoint();
        }
        for (std::size_t n = 0; n < costs; ++n)
        {
            const auto cost = in.as<std::uint64_t>();
            if (cost == 0 || cost > std::numeric_limits<std::uint8_t>::max())
            {
                invalid_checkpoint();
            }
            board.move_cost.push_back(static_cast<std::uint8_t>(cost));
        }

        // Checks the board as it is made.
        session->board_ = rules::SharedBattlefield{std::move(board)};
    }
    session->random_.value = in.as<std::uint64_t>();
    session->round_ = in.as<unsigned>();
    session->revision_ = in.as<std::uint64_t>();
    session->actor_ = in.as<EntityId>();
    session->outcome_ = in.as<rules::Outcome>();
    session->morale_threshold_ = in.as<unsigned>();
    session->outdoors_ = in.as<bool>();
    session->escape_ends_fight_ = in.as<bool>();
    if (const auto side = in.as<unsigned>(); side < 4)
    {
        session->escape_side_ = side;
    }
    session->party_facing_ = in.as<int>();
    session->party_move_modifier_ = in.as<int>();
    session->crystals_ = in.as<bool>();
    if (const auto colour = in.as<unsigned>(); colour < 3)
    {
        session->crystal_ = colour;
    }
    session->hostile_hit_points_percent_ = in.as<int>();
    session->turning_tries_ = in.as<int>();
    session->turning_penalty_ = in.as<int>();
    session->fight_end_round_ = in.as<unsigned>();
    session->round_limit_reached_ = in.as<bool>();
    if (in.as<bool>())
    {
        rules::Romance romance;
        romance.member = in.text();
        romance.npc = in.text();
        romance.member_love = in.as<int>();
        romance.npc_love = in.as<int>();
        session->romance_ = std::move(romance);
        session->lover_ = in.as<EntityId>();
        session->beloved_ = in.as<EntityId>();
    }
    const auto clouds = in.as<std::size_t>();
    if (clouds > 64)
    {
        invalid_checkpoint();
    }
    for (std::size_t n = 0; n < clouds; ++n)
    {
        Cloud cloud;
        cloud.caster = in.as<EntityId>();
        cloud.index = in.as<int>();
        cloud.corner = {in.as<int>(), in.as<int>()};
        const auto kind = in.as<unsigned>();
        if (kind > static_cast<unsigned>(CloudKind::acid))
        {
            invalid_checkpoint();
        }
        cloud.kind = static_cast<CloudKind>(kind);
        for (auto &covers : cloud.covers)
        {
            covers = in.as<bool>();
        }
        session->clouds_.push_back(cloud);
    }
    const auto blasts = in.as<std::size_t>();
    if (blasts > 64)
    {
        invalid_checkpoint();
    }
    for (std::size_t n = 0; n < blasts; ++n)
    {
        DelayedBlast blast;
        blast.caster = in.as<EntityId>();
        blast.index = in.as<int>();
        blast.cell = {in.as<int>(), in.as<int>()};
        blast.level = in.as<int>();
        session->blasts_.push_back(blast);
    }
    const auto ordered = in.as<std::size_t>();
    if (ordered > 256)
    {
        invalid_checkpoint();
    }
    for (std::size_t n = 0; n < ordered; ++n)
    {
        session->turn_order_.push_back(in.as<EntityId>());
    }
    if (session->morale_threshold_ > 100 || session->hostile_hit_points_percent_ < 0 ||
        session->hostile_hit_points_percent_ > 100)
    {
        invalid_checkpoint();
    }
    const auto count = in.as<std::size_t>();
    if (count > 256)
    {
        invalid_checkpoint();
    }
    for (std::size_t fighter_index = 0; fighter_index < count; ++fighter_index)
    {
        Fighter f;
        f.id = in.as<EntityId>();
        f.name = in.text();
        f.definition = in.text();
        f.side = in.as<Side>();
        f.cell = {in.as<int>(), in.as<int>()};
        f.footprint = {in.as<int>(), in.as<int>()};
        f.facing_left = in.as<bool>();
        const auto numbers = Combatant::decode(in.text(), session->game_);
        if (!numbers)
        {
            invalid_checkpoint();
        }
        f.numbers = *numbers;
        f.hit_points = in.as<int>();
        f.condition = in.as<Condition>();
        f.overkill = in.as<int>();
        f.initiative = in.as<int>();
        f.half_moves = in.as<int>();
        f.attacks_left = {in.as<int>(), in.as<int>()};
        f.surprised = in.as<bool>();
        f.attack_phase = in.as<int>();
        f.sweep_budget = in.as<int>();
        f.direction = in.as<int>();
        f.flank_count = in.as<int>();
        f.flank_spread = in.as<int>();
        f.guarding = in.as<bool>();
        f.fleeing = in.as<bool>();
        f.turned = in.as<bool>();
        f.tried_turning = in.as<bool>();
        f.turn_attempts = in.as<int>();
        f.cast_allowed = in.as<bool>();
        f.pending_spell = in.as<int>();
        f.aiming = in.as<int>();
        f.picks_left = in.as<int>();
        f.blast_delay = in.as<int>();
        f.own_side = in.as<Side>();
        f.item_use_allowed = in.as<bool>();
        f.using_item = in.as<int>();
        if (session->kit())
        {
            const auto source =
                std::ranges::find(f.numbers.items, f.using_item, &UsableItem::ordinal);
            const bool charged = source != f.numbers.items.end() && !source->scroll;
            f.pending_spell = kit_saved_spell(f.pending_spell, charged, false);
            f.aiming = kit_saved_spell(f.aiming, charged, false);
        }
        f.stance = in.as<int>();
        f.lock = in.as<EntityId>();
        f.arrival_round = in.as<int>();
        if (const auto before = in.text(); !before.empty())
        {
            f.before_animation = Combatant::decode(before, session->game_);
            if (!f.before_animation)
            {
                invalid_checkpoint();
            }
        }
        const auto picked = in.as<std::size_t>();
        if (picked > 8 || (f.pending_spell && !spell(f.pending_spell)) ||
            (f.aiming && !spell(f.aiming)))
        {
            invalid_checkpoint();
        }
        for (std::size_t n = 0; n < picked; ++n)
        {
            f.picked.push_back(in.as<EntityId>());
        }
        f.shot_item = in.as<std::uint64_t>();
        const auto counted = in.as<std::size_t>();
        if (counted > 255)
        {
            invalid_checkpoint();
        }
        for (std::size_t n = 0; n < counted; ++n)
        {
            const auto ordinal = in.as<int>();
            f.item_ids.emplace_back(ordinal, in.as<std::uint64_t>());
        }
        read_gear(in, f, content);
        if (f.condition > Condition::stoned || f.attack_phase < 0 || f.attack_phase > 1 ||
            f.direction < 0 || f.direction > 7)
        {
            invalid_checkpoint();
        }
        session->fighters_.push_back(std::move(f));
    }
    const auto entries = in.as<std::size_t>();
    for (std::size_t n = 0; n < entries; ++n)
    {
        Message message;
        message.source = in.text();
        const auto arguments = in.as<std::size_t>();
        for (std::size_t a = 0; a < arguments; ++a)
        {
            rules::MessageArgument argument;
            argument.name = in.text();
            argument.value = in.text();
            argument.translate = in.as<bool>();
            if (argument.name == log_detail_argument)
            {
                message.detail = std::move(argument.value);
            }
            else
            {
                message.arguments.push_back(std::move(argument));
            }
        }
        session->log_->push_back({english(message), std::move(message)});
    }
    if (session->buck_rogers())
    {
        session->read_ground(in);
    }
    if (remembers_allies)
    {
        session->allies_attacked_ = in.as<bool>();
        const auto woken = in.as<std::size_t>();
        if (woken > session->fighters_.size())
        {
            invalid_checkpoint();
        }
        for (std::size_t n = 0; n < woken; ++n)
        {
            const auto id = in.as<EntityId>();
            session->woken_by_win_.emplace_back(id, in.as<int>());
        }
    }
    // Earlier checkpoints kept costs and cover but lacked the underlying
    // native terrain IDs. Format 34 requires its complete terrain data.
    if (buck_terrain)
    {
        if (in.text() != "BUCKTERRAIN1")
        {
            throw std::runtime_error("Invalid Buck Rogers combat terrain");
        }
        auto field = session->board_.get();
        const auto first = in.as<unsigned>();
        const auto size = in.as<std::size_t>();
        if (first > 1 || size != field.terrain.size() || size != field.move_cost.size())
        {
            throw std::runtime_error("Invalid Buck Rogers combat terrain");
        }
        field.buck_first_tile = static_cast<std::uint8_t>(first);
        field.buck_terrain.reserve(size);
        for (std::size_t i = 0; i < size; ++i)
        {
            const auto kind = in.as<unsigned>();
            if (kind == 0 || kind > combat_terrain_kinds ||
                combat_ground(kind) != field.terrain[i] ||
                combat_terrain(kind).cost != field.move_cost[i])
            {
                throw std::runtime_error("Invalid Buck Rogers combat terrain");
            }
            field.buck_terrain.push_back(static_cast<std::uint8_t>(kind));
        }

        // Makes a new board with the terrain IDs, checked again as a battlefield.
        session->board_ = rules::SharedBattlefield{std::move(field)};
    }
    if (moving)
    {
        MoveOrigin origin{{in.as<int>(), in.as<int>()}, in.as<int>(), in.as<int>(), in.as<bool>()};
        const auto *actor = session->find(session->actor_);
        if (!actor || !actor->able() || actor->helpless() || session->buck_rogers() ||
            session->outcome_ != rules::Outcome::ongoing ||
            dark_queen != (session->game_ == GoldBoxGame::dark_queen_of_krynn) ||
            !session->board_->contains(origin.cell) ||
            origin.cell.x > session->board_->width - actor->footprint.width ||
            origin.cell.y > session->board_->height - actor->footprint.height ||
            origin.half_moves <= 0 || origin.direction < 0 || origin.direction > 7)
        {
            invalid_checkpoint();
        }
        session->move_origin_ = origin;
    }
    if (summoning)
    {
        const auto mask = in.text();
        if (mask.size() != session->board_->terrain.size() ||
            mask.find_first_not_of("01") != std::string::npos)
        {
            throw std::runtime_error("Invalid summoning terrain in combat checkpoint");
        }
        for (const char bit : mask)
        {
            session->summoning_ground_.push_back(bit == '1');
        }
    }
    if (lost_gear)
    {
        const auto game = session->game_;
        const auto lost_count = in.as<std::size_t>();
        if ((!vga_engine(game) && game != GoldBoxGame::unlimited_adventures) || !lost_count ||
            lost_count > session->fighters_.size())
        {
            invalid_checkpoint();
        }
        for (std::size_t i = 0; i < lost_count; ++i)
        {
            auto *fighter = session->find(in.as<EntityId>());
            if (!fighter || fighter->equipment_destroyed)
            {
                invalid_checkpoint();
            }
            fighter->equipment_destroyed = true;
        }
    }
    const bool order_known = std::ranges::all_of(session->turn_order_,
                                                 [&session](EntityId id)
                                                 {
                                                     return session->find(id) != nullptr;
                                                 });
    if (!in.finished() || !order_known)
    {
        invalid_checkpoint();
    }
    // Older Treasures and Dark Queen checkpoints retained initiative but never
    // recorded a queue. Recover the unacted turns, keeping roster order for ties.
    if ((session->treasures() || session->game_ == GoldBoxGame::dark_queen_of_krynn) &&
        session->outcome_ == rules::Outcome::ongoing && session->turn_order_.empty())
    {
        for (const auto &fighter : session->fighters_)
        {
            if (fighter.id != session->actor_ && fighter.able() && fighter.initiative > 0)
            {
                session->turn_order_.push_back(fighter.id);
            }
        }
        std::ranges::stable_sort(session->turn_order_, std::greater{}, [&](EntityId id)
                                 { return session->find(id)->initiative; });
    }
    return session;
}

} // namespace opengold::original::detail
