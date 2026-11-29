#include "features/changer/Changer.h"
#include "features/changer/catalog/catalog.h"
#include "features/changer/loadout/loadout.h"
#include "game/hook.h"
#include "sdk/client/CCS2WeaponGraphController.h"
#include "sdk/client/CCSPlayerController.h"
#include "sdk/client/C_CSPlayerPawn.h"
#include "sdk/client/C_CSWeaponBase.h"

#include <utility>

namespace oc::changer {

namespace {

void detour(CCS2WeaponGraphController *Controller, C_CSWeaponBase *Weapon);

InlineHook<detour> Hook{CCS2WeaponGraphController::ReflectWeaponStateLink};

bool holdsInspect(CCS2WeaponGraphController &Controller,
                  C_CSWeaponBase &Weapon) {
  if (Weapon.m_bInspectShouldLoop() || Controller.InspectPhase() == 0) {
    return false;
  }
  const auto State = Weapon.m_iWeaponGameplayAnimState();
  if (State == C_CSWeaponBase::IdleState) {
    return Weapon.m_flInspectCancelCompleteTime() == 0.0F &&
           !Controller.InspectComplete();
  }
  const auto CachedState = Controller.CachedState();
  return State == C_CSWeaponBase::InspectState &&
         (CachedState == C_CSWeaponBase::InspectState ||
          CachedState == C_CSWeaponBase::InspectEndState) &&
         Weapon.m_flWeaponGameplayAnimStateTimestamp() <
             Controller.CachedTimestamp();
}

bool restarts(CCS2WeaponGraphController &Controller, C_CSWeaponBase &Weapon) {
  return Weapon.m_iWeaponGameplayAnimState() == C_CSWeaponBase::InspectState &&
         Weapon.m_bInspectShouldLoop() &&
         Controller.InspectPhase() ==
             CCS2WeaponGraphController::InspectOutroPhase;
}

bool ourHudKnife(CCS2WeaponGraphController &Controller,
                 C_CSWeaponBase &Weapon) {
  C_CSPlayerPawn *const Pawn = CCSPlayerController::getLocalPawn();
  if (Pawn == nullptr || Pawn->getHudArmsGraph() != &Controller) {
    return false;
  }
  const auto Items = Changer::get().loadout();
  return Items->knifeById(Weapon.getItem().getItemId(),
                          Changer::get().catalog().Ids) != nullptr;
}

void detour(CCS2WeaponGraphController *Controller, C_CSWeaponBase *Weapon) {
  if (Weapon != nullptr && holdsInspect(*Controller, *Weapon) &&
      ourHudKnife(*Controller, *Weapon)) {
    auto &CachedState = Controller->CachedState();
    float &CachedTimestamp = Controller->CachedTimestamp();
    const auto State =
        std::exchange(CachedState, Weapon->m_iWeaponGameplayAnimState());
    const float Timestamp = std::exchange(
        CachedTimestamp, Weapon->m_flWeaponGameplayAnimStateTimestamp());
    Hook.original(Controller, Weapon);
    CachedState = State;
    CachedTimestamp = Timestamp;
    return;
  }
  if (Weapon != nullptr && restarts(*Controller, *Weapon) &&
      ourHudKnife(*Controller, *Weapon)) {
    Controller->CachedState() = 0;
  }
  Hook.original(Controller, Weapon);
}

} // namespace

} // namespace oc::changer
