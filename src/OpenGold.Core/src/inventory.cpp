#include "opengold/inventory.h"
#include <algorithm>
#include <limits>
#include <stdexcept>

namespace opengold
{
std::optional<std::reference_wrapper<const InventoryItem>> Inventory::find(std::uint64_t id) const
{
    const auto it = std::find_if(items_.begin(), items_.end(),
                                 [&](const auto &item)
                                 {
                                     return item.id == id;
                                 });
    if (it == items_.end())
    {
        return std::nullopt;
    }
    return std::cref(*it);
}

std::uint64_t Inventory::add(NewItem item)
{
    if (!item.quantity || item.definition_id.find_first_not_of(" \t\r\n") == std::string::npos ||
        item.name.find_first_not_of(" \t\r\n") == std::string::npos)
    {
        throw std::runtime_error(
            "An inventory item needs a definition, name and positive quantity");
    }
    if (next_id_ == std::numeric_limits<std::uint64_t>::max())
    {
        throw std::runtime_error("Inventory item IDs exhausted");
    }
    items_.push_back({next_id_, std::move(item.definition_id), std::move(item.name), item.quantity,
                      item.original_type});
    return next_id_++;
}

std::uint64_t Inventory::add_after(std::uint64_t previous, NewItem item)
{
    const auto position = std::ranges::find(items_, previous, &InventoryItem::id);
    if (position == items_.end())
        throw std::runtime_error("Unknown inventory item");
    const auto index = position - items_.begin() + 1;
    const auto id = add(std::move(item));
    std::rotate(items_.begin() + index, items_.end() - 1, items_.end());
    return id;
}

void Inventory::rename(std::uint64_t id, std::string name)
{
    const auto it = std::find_if(items_.begin(), items_.end(),
                                 [&](const auto &item)
                                 {
                                     return item.id == id;
                                 });
    if (it == items_.end() || name.find_first_not_of(" \t\r\n") == std::string::npos)
    {
        throw std::runtime_error("Unknown item or empty name");
    }
    it->name = std::move(name);
}

void Inventory::redefine(std::uint64_t id, std::string definition_id)
{
    const auto it = std::find_if(items_.begin(), items_.end(),
                                 [&](const auto &item)
                                 {
                                     return item.id == id;
                                 });
    if (it == items_.end() || definition_id.empty())
    {
        throw std::runtime_error("Unknown item or empty definition");
    }
    it->definition_id = std::move(definition_id);
}

void Inventory::replace(std::uint64_t id, NewItem item)
{
    const auto found = std::ranges::find(items_, id, &InventoryItem::id);
    if (found == items_.end() || !item.quantity || item.name.empty() || item.definition_id.empty())
        throw std::runtime_error("Invalid inventory replacement");
    *found = {id, std::move(item.definition_id), std::move(item.name), item.quantity,
              item.original_type};
}

void Inventory::set_quantity(std::uint64_t id, std::uint32_t quantity)
{
    const auto it = std::find_if(items_.begin(), items_.end(),
                                 [&](const auto &item)
                                 {
                                     return item.id == id;
                                 });
    if (!quantity || it == items_.end())
    {
        throw std::runtime_error("Unknown item or empty quantity");
    }
    it->quantity = quantity;
}

void Inventory::remove(std::uint64_t id, std::uint32_t quantity)
{
    const auto it = std::find_if(items_.begin(), items_.end(),
                                 [&](const auto &item)
                                 {
                                     return item.id == id;
                                 });
    if (!quantity || it == items_.end() || quantity > it->quantity)
    {
        throw std::runtime_error("Invalid inventory removal");
    }
    if (quantity == it->quantity)
    {
        items_.erase(it);
    }
    else
    {
        it->quantity -= quantity;
    }
}
} // namespace opengold
