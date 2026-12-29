#pragma once

#include <cstddef>
#include <cstdint>

namespace florr::world {

// Soft watermarks for optional population growth. Player bodies, equipment,
// combat effects, travel and earned drops retain the existing hard ceilings.
struct PopulationLimits {
  std::size_t map_entities{65'536};
  std::size_t map_drops{32'768};
  std::size_t placement_attempts{16'384};
  std::size_t wild_summons{1'024};
};

inline bool population_pressure(bool paused, std::size_t used, std::size_t limit) {
  // Resume below 90%. Integer division must also permit recovery for tiny limits.
  return paused ? used * 10 >= limit * 9 : used >= limit;
}

// Written only by the map owner. The router snapshots global pressure before
// dispatching workers, so no spawn has to take a lock or walk other maps.
struct PopulationBudget {
  PopulationLimits limits;
  bool enabled{}, global_pressure{}, entity_pressure{}, drop_pressure{};
  std::size_t placements{}, summons{};
  std::uint64_t deferred_refills{}, refused_summons{}, refused_admin{};

  void begin_step() {
    placements = summons = 0;
  }

  bool available(std::size_t entities, std::size_t drops) {
    if (!enabled) return true;
    entity_pressure = population_pressure(entity_pressure, entities, limits.map_entities);
    drop_pressure = population_pressure(drop_pressure, drops, limits.map_drops);
    return !global_pressure && !entity_pressure && !drop_pressure;
  }

  bool allow_refill(std::size_t entities, std::size_t drops) {
    if (!enabled) return true;
    if (placements < limits.placement_attempts && available(entities, drops)) return true;
    ++deferred_refills;
    return false;
  }

  bool allow_summon(std::size_t entities, std::size_t drops) {
    if (!enabled) return true;
    if (summons < limits.wild_summons && available(entities, drops)) {
      ++summons;
      return true;
    }
    ++refused_summons;
    return false;
  }
};

}  // namespace florr::world
