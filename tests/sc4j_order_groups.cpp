// Independent behavior checks. Reference revisions are listed in THIRD_PARTY.md.
#include <cassert>
#include <cstdio>
#include <memory>
#include "actions.h"

using namespace bwgame;

// Exercise actual order insertion and control-group commands without game assets.
struct Scenario {
    global_state global{};
    game_state game{};
    std::unique_ptr<state> world{new state{}};
    action_state actions{};
    order_type_t move{}, guard{}, death{}, construction{}, reset{};
    unit_type_t marine{};
    sprite_t sprite{};

    Scenario() {
        world->global = &global;
        world->game = &game;
        move.id = Orders::Move;
        guard.id = Orders::PlayerGuard;
        construction.id = Orders::ConstructingBuilding;
        reset.id = Orders::ResetCollision;
        death.id = Orders::Die;
        marine.id = UnitTypes::Terran_Marine;
        game.order_can_be_queued101[size_t(move.id)] = 1;
    }

    unit_t* spawn() {
        auto* unit = world->units_container.top();
        world->units_container.pop();
        unit->unit_type = &marine;
        unit->sprite = &sprite;
        unit->order_type = &move;
        return unit;
    }
};

static void checkOrders(bool remastered) {
    Scenario s;
    s.game.remastered_replay159 = remastered;
    s.game.remastered_scv159 = remastered;  // admitted SC:R build 10145
    action_functions f(*s.world, s.actions);
    auto* unit = s.spawn();
    for (int i = 0; i < 9; ++i)
        f.issue_order(unit, true, &s.move, xy{i, 0});
    assert(unit->order_queue_count == 8);
    assert(unit->order_queue.back().target.position.x == 7);

    // Internal replacement of a different, non-interruptible order follows
    // the recording's rules. User Shift commands above are capped in both.
    f.set_queued_order(unit, false, &s.guard, {});
    assert(unit->order_queue_count == (remastered ? 8 : 9));
    assert(unit->order_queue.back().order_type == (remastered ? &s.move : &s.guard));
    if (remastered) {
        unit->order_type = &s.construction;
        f.set_queued_order(unit, false, &s.reset, {});
        assert(unit->order_queue_count == 9);
        assert(unit->order_queue.back().order_type == &s.reset);
    }
}

static void checkGroups() {
    Scenario s;
    action_functions f(*s.world, s.actions);
    auto& selection = s.actions.selection[0];
    auto* a = s.spawn();
    auto* b = s.spawn();
    auto* c = s.spawn();
    auto* d = s.spawn();
    selection.push_back(d);
    assert(f.action_control_group(0, 4, 0));
    selection.clear();
    selection.push_back(a);
    selection.push_back(b);
    assert(f.action_control_group(0, 4, 0));
    selection.clear();
    selection.push_back(b);
    selection.push_back(c);
    assert(f.action_control_group(0, 4, 2));
    selection.clear();
    assert(f.action_control_group(0, 4, 1));
    assert(selection.size() == 3 && selection[0] == a && selection[1] == b && selection[2] == c);
    a->order_type = &s.death;
    a->order_state = 1;
    assert(f.action_control_group(0, 4, 1));
    assert(selection.size() == 2 && selection[0] == c && selection[1] == b);
    ++b->unit_id_generation;
    assert(f.action_control_group(0, 4, 1));
    assert(selection.size() == 1 && selection[0] == c);
}

int main() {
    checkOrders(false);
    checkOrders(true);
    checkGroups();
    std::puts("PASS classic and remastered order queues; replace, append, recall and prune control groups");
}
