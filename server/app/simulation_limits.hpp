#pragma once

#include "core/json.hpp"
#include "world/population_budget.hpp"
#include "world/world_limits.hpp"

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>

namespace florr::app {

struct SimulationLimits {
  world::PopulationLimits population;
  std::size_t total_entities{262'144};
  std::size_t crystal_rooms{128};
  std::size_t termite_mounds{64};
  std::size_t private_starts{4};

  static SimulationLimits parse(std::string_view text) {
    SimulationLimits result;
    const auto json = core::parse_json(text);
    for (const auto& [key, item] : json.members()) {
      const auto number = item.as_integer();
      const auto value = [&](std::size_t ceiling) {
        if (number < 1 || static_cast<std::uint64_t>(number) > ceiling)
          throw std::invalid_argument("Invalid simulation limit: " + key);
        return static_cast<std::size_t>(number);
      };
      if (key == "totalEntities") result.total_entities = value(16'777'216);
      else if (key == "mapEntities") result.population.map_entities = value(world::limits::maximum_entities);
      else if (key == "mapDrops") result.population.map_drops = value(world::limits::maximum_drops);
      else if (key == "placementAttempts") result.population.placement_attempts = value(1'048'576);
      else if (key == "wildSummons") result.population.wild_summons = value(world::limits::maximum_entities);
      else if (key == "crystalRooms") result.crystal_rooms = value(1024);
      else if (key == "termiteMounds") result.termite_mounds = value(1024);
      else if (key == "privateStarts") result.private_starts = value(1024);
      else throw std::invalid_argument("Unknown simulation limit: " + key);
    }
    return result;
  }
};

// Published only at simulation boundaries. No worker-owned containers are
// inspected by a concurrent management request.
struct SimulationUsage {
  std::size_t entities{}, drops{}, crystal_rooms{}, termite_mounds{};
  std::uint64_t denied_starts{}, deferred_refills{}, refused_summons{}, refused_admin{};
  bool global_pressure{};
};

}  // namespace florr::app
