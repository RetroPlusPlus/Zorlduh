#include "game/scripting.h"

#include "game/sim.h"

namespace zorlduh {

const ScriptKit::Bindings<GameState>& gameBindings() {
    static const ScriptKit::Bindings<GameState> bindings{
        {MessageShowing, [](const GameState& state) { return state.dialog.showing() || !state.messages.empty(); }},
        {HasPass, &GameState::hasPass},
        {Coins, &GameState::coins},
        {GuardAside, &GameState::guardAside},
        {AlarmRaised, &GameState::alarmRaised},
        {PassChestOpen, &GameState::passChestOpen},
        {CoinChestOpen, &GameState::coinChestOpen},
        {Hearts, &GameState::hearts},
    };
    return bindings;
}

const ActorKit::Handlers<GameState>& gameHandlers() {
    static const ActorKit::Handlers<GameState> handlers{
        {Say, [](GameState& state, ActorKit::Id, const ScriptKit::Arguments& arguments) {
             state.messages.push_back(Message{.text = arguments.text(0),
                                              .material = arguments.word<Material>(1),
                                              .style = arguments.word<MessageStyle>(2)});
         }},
        {Died, [](GameState& state, ActorKit::Id, const ScriptKit::Arguments&) {
             state.events.push_back(EnemyDied{});
         }},
        {Taken, [](GameState& state, ActorKit::Id, const ScriptKit::Arguments&) {
             state.events.push_back(PickupTaken{});
         }},
    };
    return handlers;
}

}  // namespace zorlduh
