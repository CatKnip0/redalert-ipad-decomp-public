// Units pushing past each other.
#include "collision.h"

cCollisionManager *g_CollisionManager;

void cCollisionManager::DestroyInstance()
{
    if (g_CollisionManager)
        delete g_CollisionManager;
    g_CollisionManager = 0;
}

s32 cCollisionManager::ComparePairs(cColPair *const *a, cColPair *const *b)
{
    return (*a)->next_check > (*b)->next_check ? 1 : -1;
}

s32 cCollisionManager::CompareSlots(const s32 *a, const s32 *b)
{
    return *a > *b ? 1 : -1;
}

void cCollisionManager::ClearPairWaits(cColPair *pair)
{
    if (pair->slower->GetColStatus() == 1)
        pair->slower->SetColStatus(0);
    if (pair->faster->GetColStatus() == 1)
        pair->faster->SetColStatus(0);
}

u8 CheckInRadius(fixed x, fixed z, fixed radius, fixed centre_x, fixed centre_z)
{
    fixed dx = centre_x - x, dz = centre_z - z;
    return FixMul(dx, dx) + FixMul(dz, dz) < FixMul(radius, radius);
}

void cCollisionManager::RemovePair(s32 index)
{
    cColPair *pair = all[index];
    pair->slower->RemColPair(pair);
    pair->faster->RemColPair(pair);
    queue.RemoveAt(queue.Find(pair));
    delete pair;
    all.RemoveAt(index);
}

static inline bool IsPositive(fixed a) { return a > 0; }
static inline bool IsNegative(fixed a) { return a < 0; }

// A point beside one unit's way for the other to go round, or to step aside to.
// -1: the other one is not in the way, 0: no room, 1: found.
s32 cCollisionManager::GetAvoidPoint(CUnit *a, CUnit *b, bool a_moves, PVector3 *result, s32 *layer, u8 check_from,
                                    fixed from_x, fixed from_z, s32 from_layer)
{
    PVector3 way, origin, between, at;
    fixed along;
    if (a_moves) {
        origin = a->position;
        *layer = a->layer;
        way = a->direction;
        between = a->position - b->position;
        way.y = 0;
        way.Normalize2();
        along = PVector3_Dot(&between, &way);
    } else {
        origin = b->position;
        *layer = b->layer;
        way = b->direction;
        between = a->position - b->position;
        way.y = 0;
        way.Normalize2();
        along = PVector3_Dot(&between, &way);
    }
    s32 found = 1;
    if (a_moves && IsPositive(along))
        found = -1;
    if (!a_moves && IsNegative(along))
        found = -1;
    if (found < 0)
        return found;
    between.y = 0;
    between.Normalize2();
    if (a_moves)
        at = origin - Vec16_16_Scale(way, along);
    else
        at = a->position;
    PVector3 side;
    side.x = -way.z;
    side.z = way.x;
    side.y = 0;
    fixed room = FixMul(a->GetHRadius() + b->GetHRadius(), FIXED(1.3));
    s32 which = PVector3_Dot(&between, &side);
    PVector3 to;
    if (which < 0)
        to = at + Vec16_16_Scale(side, room);
    else
        to = at - Vec16_16_Scale(side, room);
    Terrain *terrain = CSceneManager::GetInstance()->world->terrain;
    s32 x0 = CELL(origin.x, terrain->cell_size), z0 = CELL(origin.z, terrain->cell_size);
    s32 x1 = CELL(to.x, terrain->cell_size), z1 = CELL(to.z, terrain->cell_size);
    bool open = Pathfinder_IsWalkable(x0, z0, *layer, x1, z1, *layer, 1) ? true : false;
    if (open && check_from) {
        s32 size = terrain->cell_size;
        open = Pathfinder_IsWalkable(CELL(from_x, size), CELL(from_z, size), from_layer, x1, z1, *layer, 1);
    }
    if (open) {
        to.y = CTerrainEOS_GetHeight(terrain, &to, *layer);
        *result = to;
        return 1;
    }
    if (which < 0)
        to = at - Vec16_16_Scale(side, room);
    else
        to = at + Vec16_16_Scale(side, room);
    s32 x2 = CELL(to.x, terrain->cell_size), z2 = CELL(to.z, terrain->cell_size);
    if (!Pathfinder_IsWalkable(x0, z0, *layer, x2, z2, *layer, 1))
        return 0;
    found = 1;
    if (check_from) {
        s32 size = terrain->cell_size;
        if (!Pathfinder_IsWalkable(CELL(from_x, size), CELL(from_z, size), from_layer, x2, z2, *layer, 1))
            found = 0;
    }
    to.y = CTerrainEOS_GetHeight(terrain, &to, *layer);
    *result = to;
    return found;
}

void cCollisionManager::ReleasePair(cColPair *pair, s32 delay, bool clear)
{
    if (pair->contact_index >= 0) {
        free_contact.Push(pair->contact_index);
        contact[pair->contact_index] = 0;
        pair->contact_index = -1;
        if (clear)
            ClearPairWaits(pair);
    }
    if (pair->near_index >= 0) {
        free_near.Push(pair->near_index);
        near[pair->near_index] = 0;
        pair->near_index = -1;
        if (clear)
            ClearPairWaits(pair);
    }
    pair->next_check = delay + g_GameTime;
}

void cCollisionManager::ResolvePair(cColPair *pair)
{
    if (g_RedAlert3->online == 1)
        return;
    if (pair->flags & 1)
        return;
    s32 moving = pair->slower->IsMoving();
    if (moving)
        moving = 1;
    if (pair->faster->IsMoving())
        moving |= 2;
    switch (moving) {
    case 1: {
        PVector3 to;
        s32 to_layer;
        s32 found = GetAvoidPoint(pair->slower, pair->faster, true, &to, &to_layer, false, 0, 0, 0);
        if (found == 1) {
            pair->flags |= 4;
            pair->faster->flags |= FLAG_SIDE_STEP;
            pair->faster->DoAction(ORDER_MOVE, -1, to.x, to.y, to.z, to_layer, 0);
        } else if (found == 0) {
            pair->Retry();
            pair->slower->SetColStatus(1);
            ReleasePair(pair, FIXED(0.1), false);
        }
        break;
    }
    case 2:
    case 3: {
        s32 x, z, layer;
        pair->faster->GetNextWP(&x, &z, &layer);
        PVector3 from = pair->slower->position;
        u8 check = CheckInRadius(from.x, from.z, pair->slower->GetSRadius() + pair->faster->GetSRadius(), x, z);
        s32 index = -1;
        u8 passed = 0;
        if (!check) {
            check = 1;
        } else {
            index = pair->faster->GetNNextWP(-1, &x, &z, &layer);
            if (index < 0) {
                pair->Retry();
                pair->faster->SetColStatus(1);
                ReleasePair(pair, FIXED(0.1), false);
                return;
            }
            passed = 1;
        }
        PVector3 to;
        s32 to_layer;
        s32 found = GetAvoidPoint(pair->slower, pair->faster, false, &to, &to_layer, check, x, z, layer);
        if (found == 1) {
            s32 next_x, next_z, next_layer;
            bool advance = passed || !pair->faster->IsWPReached();
            if (!advance) {
                if (pair->faster->GetNNextWP(index, &next_x, &next_z, &next_layer) >= 0) {
                    if (FixMul(to.x - next_x, to.x - next_x) + FixMul(to.z - next_z, to.z - next_z) <
                        FixMul(x - next_x, x - next_x) + FixMul(z - next_z, z - next_z))
                        advance = true;
                }
            }
            if (advance)
                pair->faster->SkipWP();
            pair->faster->SetNextWP(to.x, to.z, to_layer);
            pair->faster->SetWPReached(false);
        } else {
            if (moving == 2) {
                found = GetAvoidPoint(pair->faster, pair->slower, true, &to, &to_layer, false, 0, 0, 0);
                if (found == 1) {
                    pair->flags |= 4;
                    pair->slower->flags |= FLAG_SIDE_STEP;
                    pair->slower->DoAction(ORDER_MOVE, -1, to.x, to.y, to.z, to_layer, 0);
                    break;
                }
            }
            if (found == 0) {
                pair->Retry();
                pair->faster->SetColStatus(1);
                ReleasePair(pair, FIXED(0.1), false);
            }
        }
        break;
    }
    }
}

// Stat 19: crushes others, stat 20: can be crushed. Flag 1 marks a pair of enemies of which one can crush the other.
void cCollisionManager::CreatePair(CUnit *a, CUnit *b)
{
    if (!a || !b)
        return;
    fixed speed_a = a->GetMaxSpeed(), speed_b = b->GetMaxSpeed();
    fixed speeds = speed_b + speed_a;
    if (speeds > 0 && a->IsAirUnit() == b->IsAirUnit()) {
        cColPair *pair = new cColPair;
        if (a->GetAllegiance() != b->GetAllegiance()) {
            s32 a_crushes = Level_GetUnitStats(a->GetSubType(), 19);
            s32 b_crushes = Level_GetUnitStats(b->GetSubType(), 19);
            s32 a_soft = Level_GetUnitStats(a->GetSubType(), 20);
            s32 b_soft = Level_GetUnitStats(b->GetSubType(), 20);
            if (a_soft * 2 + a_crushes != b_soft * 2 + b_crushes)
                pair->flags |= 1;
        }
        if (speed_a <= speed_b) {
            pair->slower = a;
            pair->faster = b;
        } else {
            pair->slower = b;
            pair->faster = a;
        }
        pair->slower->AddColPair(pair);
        pair->faster->AddColPair(pair);
        PVector3 between;
        Vec16_16_Sub(&between, &pair->slower->position, &pair->faster->position);
        between.y = 0;
        fixed distance = PVector3_Length(&between);
        pair->next_check = MIN(1, FixDiv(distance - pair->slower->GetSRadius() - pair->faster->GetSRadius(), speeds)) + g_GameTime;

        all.Push(pair);
        queue.Push(pair);
    }
}

// Once a frame: the pairs that are due, in steps of 0.05 s.
void cCollisionManager::Update()
{
    fixed now = g_PrevGameTime;
    do {
        now += FIXED(0.05);
        if (now >= g_GameTime)
            now = g_GameTime;
        while (CountOf(queue) != 0) {
            cColPair *pair = TopOf(queue);
            if (now < pair->next_check)
                break;
            pair = queue.DeQ();
            fixed speed_a = pair->slower->GetMaxSpeed(), speed_b = pair->faster->GetMaxSpeed();
            PVector3 between;
            Vec16_16_Sub(&between, &pair->slower->position, &pair->faster->position);
            between.y = 0;
            fixed distance = PVector3_Length(&between);
            if (distance < pair->slower->GetHRadius() + pair->faster->GetHRadius()) {
                if (pair->contact_index < 0) {
                    if (free_contact.count == 0) {
                        pair->contact_index = contact.Push(pair);
                    } else {
                        pair->contact_index = free_contact.DeQ();
                        contact[pair->contact_index] = pair;
                    }
                    bool crushing = false;
                    if (pair->flags & 1) {
                        if (pair->slower->GetAllegiance() != pair->faster->GetAllegiance()) {
                            s32 slower_soft = Level_GetUnitStats(pair->slower->GetSubType(), 20);
                            s32 faster_soft = Level_GetUnitStats(pair->faster->GetSubType(), 20);
                            s32 slower_crushes = Level_GetUnitStats(pair->slower->GetSubType(), 19);
                            s32 faster_crushes = Level_GetUnitStats(pair->faster->GetSubType(), 19);
                            if (slower_crushes && faster_soft && pair->slower->status == STATUS_MOVE)
                                pair->faster->TakeDamage(3000, 3, pair->slower->slot, 0);
                            if (faster_crushes && slower_soft && pair->faster->status == STATUS_MOVE)
                                pair->slower->TakeDamage(3000, 3, pair->faster->slot, 0);
                            crushing = true;
                        }
                    }
                    if (!crushing) {
                        if (pair->near_index < 0) {
                            ResolvePair(pair);
                        } else if (pair->flags & 2) {
                            pair->flags &= ~2;
                            ResolvePair(pair);
                        }
                    }
                } else if (pair->flags & 2) {
                    pair->flags &= ~2;
                    ResolvePair(pair);
                }
            } else if (distance < pair->slower->GetSRadius() + pair->faster->GetSRadius()) {
                if (pair->near_index < 0) {
                    if (free_near.count == 0) {
                        pair->near_index = near.Push(pair);
                    } else {
                        pair->near_index = free_near.DeQ();
                        near[pair->near_index] = pair;
                    }
                    ResolvePair(pair);
                } else if (pair->flags & 2) {
                    pair->flags &= ~2;
                    ResolvePair(pair);
                }
            } else {
                ReleasePair(pair, 0, true);
            }
            pair->next_check = MAX(1, FixDiv(distance - pair->slower->GetSRadius() - pair->faster->GetSRadius(),
                                             speed_a + speed_b)) + now;
            queue.Push(pair);
        }
    } while (now < g_GameTime);
}

void cCollisionManager::RegisterEnt(CUnit *unit)
{
    s32 n = units.getLength();
    for (s32 i = 0; i < n; i++) {
        if (units[i] == unit)
            return;
    }
    for (s32 i = 0; i < n; i++)
        CreatePair(unit, units[i]);
    units.Push(unit);
}

void cCollisionManager::UnRegisterEnt(CUnit *unit)
{
    s32 n = units.getLength();
    for (s32 i = 0; i < n; i++) {
        if (units[i] == unit) {
            units.RemoveAt(i);
            break;
        }
    }
    for (s32 i = 0, count = all.getLength(); i < count; i++) {
        if (all[i]->slower == unit || all[i]->faster == unit) {
            RemovePair(i);
            i--;
            count--;
        }
    }
}

cCollisionManager::cCollisionManager()
    : units(16, 16), all(16, 16), near(16, 16), contact(16, 16), queue(ComparePairs, 16, 16),
      free_near(CompareSlots, 16, 16), free_contact(CompareSlots, 16, 16)
{
}

void cCollisionManager::CreateCollisionMan()
{
    if (g_CollisionManager)
        delete g_CollisionManager;
    g_CollisionManager = new cCollisionManager;
}

cCollisionManager::~cCollisionManager()
{
    s32 n = all.getLength();
    for (s32 i = 0; i < n; i++)
        delete all[i];
}

