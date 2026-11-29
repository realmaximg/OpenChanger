#include "sdk/networksystem/CNetworkFieldChangedEventQueue.h"

#include "game/link.h"
#include "sdk/client/CEntityInstance.h"
#include "sdk/client/CGameEntitySystem.h"
#include "sdk/client/CModelState.h"

#include <cstdint>
#include <mutex>

CNetworkFieldChangedEventQueue::Pending
CNetworkFieldChangedEventQueue::findChange(CEntityInstance &Entity,
                                           const oc::AddressLink &Callback,
                                           std::int32_t Element) {
  const void *const Function = Callback.address();
  Pending Found;
  constexpr std::int32_t NoChange = -1;
  for (std::int32_t Thread = 0; Thread < m_nThreadQueues(); ++Thread) {
    ThreadQueue_t &Queue = threadQueue(Thread);
    const std::scoped_lock Lock(Queue.m_Mutex);
    for (std::int32_t Priority = 0; Priority < m_nPriorities(); ++Priority) {
      Changes_t &Changes = Queue.priority(Priority);
      for (std::int32_t Index = Changes.m_nHead(); Index != NoChange;) {
        Change_t &Change = Changes.at(Index);
        if (!Change.m_bCancelled() && Change.m_pEntity() == &Entity &&
            Change.m_pFunction() == Function &&
            Change.m_nElement() == Element) {
          Found = {
              .Object = Change.m_pObject(),
              .Value = Change.m_pValue(),
              .Priority = Priority,
          };
        }
        Index = Change.m_nNext();
      }
    }
  }
  return Found;
}

ResourceBinding_t **CNetworkFieldChangedEventQueue::queueModelChange(
    CEntityInstance &Entity, CModelState &State, std::int32_t Priority) {
  constexpr std::uint8_t WithValue = 2;
  const NetworkFieldPath_t Path{};
  const NetworkFieldChangeCallback_t Callback{
      .m_pUnused = nullptr,
      .m_pFunction = CModelState::SkeletonModelChangedLink.address(),
  };
  void *Value = nullptr;
  QueueChange(
      static_cast<std::int32_t>(CGameEntitySystem::indexOf(Entity.getHandle())),
      &Path, &CModelState::SkeletonModelChangedName(), &Entity, &State, &Value,
      Priority, WithValue, &Callback, sizeof(ResourceBinding_t *), nullptr,
      nullptr, false);
  return static_cast<ResourceBinding_t **>(Value);
}
