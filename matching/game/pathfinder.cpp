#include "pathfinder.h"

enum {
    PATH_REQUESTS = 65, PATH_WORDS = 13, PATH_RING = PATH_REQUESTS * PATH_WORDS,
    PATH_POINTS = 600, PATH_NODES = 80000
};
// A request is 13 words, and requests are numbered by the word they start at.
enum {
    REQ_STATE, REQ_X, REQ_Z, REQ_TO_X, REQ_TO_Z, REQ_TO_LAYER, REQ_CELL_X, REQ_CELL_Z, REQ_LAYER, REQ_TO_CELL_X,
    REQ_TO_CELL_Z, REQ_TO_CELL_LAYER, REQ_LENGTH
};
enum { PATH_CANCELLED = -1, PATH_QUEUED, PATH_SEARCHING, PATH_PARTIAL, PATH_FOUND };

s32 g_PathRead, g_PathWrite;
bool g_PathSearching;
s32 g_PathNodeCount;
CIdxPriorityQueue *g_PathOpen;
s32 g_PathStartX, g_PathStartZ, g_PathStartCell, g_PathStartLayer;
s32 g_PathGoalX, g_PathGoalZ, g_PathGoalCell, g_PathGoalLayer;
CPathfinderNodeFields *g_PathBest;
CPathfinderNodeFields *g_PathNoNode;
s32 g_PathRequests[PATH_RING];
s32 g_PathResults[PATH_RING][PATH_POINTS];              // only one in 13 is used
s32 *g_PathClosed[2];
CPathfinderNodeFields g_PathNodes[PATH_NODES];
CPathfinderNodeFields **g_PathNodeAt[2];

void Pathfinder_AStar_MainLoop();
void Pathfinder_AStar_Reset();

int HCompare(CPathfinderNodeFields *const *a, CPathfinderNodeFields *const *b)
{
    if ((*a)->total > (*b)->total)
        return 1;
    if ((*a)->total != (*b)->total || (*a)->estimate < (*b)->estimate)
        return -1;
    return 1;
}

s32 Pathfinder_GetPathStatus(s32 index)
{
    return g_PathRequests[index];
}

u16 Pathfinder_SaveState(CStream *stream, u16 crc)
{
    u8 buffer[4096];
    u8 *to = (u8 *)PMemCopy(buffer, g_PathRequests, sizeof(g_PathRequests));
    to = (u8 *)PMemCopy(to, &g_PathRead, 4);
    to = (u8 *)PMemCopy(to, &g_PathWrite, 4);
    s32 size = to - buffer;
    s32 stored = size;
    stream->Write(&stored, 4);
    crc = Crc16_Update(&stored, 4, crc);
    stream->Write(buffer, size);
    crc = Crc16_Update(buffer, size, crc);
    stream->Write(g_PathResults, sizeof(g_PathResults));
    return Crc16_Update(g_PathResults, sizeof(g_PathResults), crc);
}

// May a step go from a cell on one layer to this cell on another? 4 marks a ramp.
bool Pathfinder_HasCollision(s32 x, s32 layer, s32 z, s32 from_layer)
{
    Terrain *terrain = CSceneManager::GetInstance()->world->terrain;
    u8 *cells = terrain->blocked[layer];
    s32 at;
    if (layer < from_layer) {
        cells = terrain->blocked[from_layer];
        at = terrain->width * z + x;
    } else {
        at = terrain->width * z + x;
        if (from_layer == layer) {
            if (cells[at] > 10)
                return true;
            return cells[at] == 4;
        }
    }
    return cells[at] != 4;
}

static inline __attribute__((always_inline)) void SetRequest(s32 index, fixed x, fixed z, s32 layer, fixed to_x, fixed to_z, s32 to_layer, Terrain *terrain)
{
    g_PathRequests[index + REQ_X] = x;
    g_PathRequests[index + REQ_Z] = z;
    g_PathRequests[index + REQ_TO_X] = to_x;
    g_PathRequests[index + REQ_TO_Z] = to_z;
    g_PathRequests[index + REQ_TO_LAYER] = to_layer;
    g_PathRequests[index + REQ_CELL_X] = FixToInt(FixDiv(x, terrain->cell_size));
    g_PathRequests[index + REQ_CELL_Z] = FixToInt(FixDiv(z, terrain->cell_size));
    g_PathRequests[index + REQ_LAYER] = layer;
    g_PathRequests[index + REQ_TO_CELL_X] = FixToInt(FixDiv(to_x, terrain->cell_size));
    g_PathRequests[index + REQ_TO_CELL_Z] = FixToInt(FixDiv(to_z, terrain->cell_size));
    g_PathRequests[index + REQ_TO_CELL_LAYER] = to_layer;
}

s32 Pathfinder_RequestPath(fixed x, fixed z, s32 layer, fixed to_x, fixed to_z, s32 to_layer)
{
    Terrain *terrain = CSceneManager::GetInstance()->world->terrain;
    s32 index = (g_PathWrite + PATH_WORDS) % PATH_RING;
    if (index == g_PathRead)
        return -1;
    g_PathWrite = index;
    g_PathRequests[index + REQ_STATE] = PATH_QUEUED;
    SetRequest(index, x, z, layer, to_x, to_z, to_layer, terrain);
    g_PathRequests[index + REQ_LENGTH] = -1;
    return index;
}

static inline bool IsFree(const u8 *cell) { return *cell <= 10; }
static inline __attribute__((always_inline)) void SetFreeCell(Terrain *terrain, u8 *cell, s32 layer, s32 width, s32 *out_x, s32 *out_z, s32 *out_layer)
{
    *out_x = (cell - (u8 *)((s8 **)terrain->blocked)[layer]) % width;
    *out_z = (cell - (u8 *)((s8 **)terrain->blocked)[layer]) / width;
    *out_layer = layer;
}

// The first free cell from the goal towards the start.
bool Pathfinder_FirstValidPoint(s32 x0, s32 z0, s32 layer0, s32 x1, s32 z1, s32 layer1, s32 *out_x,
                                      s32 *out_z, s32 *out_layer)
{
    Terrain *terrain = CSceneManager::GetInstance()->world->terrain;
    s8 **blocked = (s8 **)terrain->blocked;
    s32 cells_x = terrain->cells_x, width = terrain->width, cells_z = terrain->cells_z;
    if (x0 < 0 || z0 < 0 || x1 < 0 || z1 < 0 || x0 >= terrain->cells_x || z0 >= terrain->cells_z || x1 >= terrain->cells_x || z1 >= terrain->cells_z)
        return false;
    if (layer0 < 0 || layer0 > 1 || layer1 < 0 || layer1 > 1)
        return false;
    *out_x = -1;
    *out_z = -1;
    *out_layer = -1;
    bool forward;
    if (x0 > x1) {
        s32 t = x0;
        x0 = x1;
        x1 = t;
        t = z0;
        z0 = z1;
        z1 = t;
        layer0 = layer1;
        forward = false;
    } else
        forward = true;
    s32 layer;
    s32 dx = x1 - x0, dz = z1 - z0;
    s32 adz = dz < 0 ? -dz : dz;
    u8 *cells[2];
    PMemSet(cells, 0, sizeof(cells));
    for (s32 i = 0; i < 2; i++) {
        cells[i] = (u8 *)blocked[i] + width * z0;
        cells[i] += x0;
    }
#define TRY_CELL                                                                \
    u8 *cell = cells[layer];                                                    \
    if (IsFree(cell)) {                                                         \
        SetFreeCell(terrain, cell, layer, width, out_x, out_z, out_layer);      \
        if (forward)                                                            \
            return true;                                                        \
    } else if (layer <= 0 && *cells[layer + 1] == 4)                            \
        layer++;
    if (dx >= adz) {
        s32 error = -(dx >> 1);
        if (dz >= 0) {
            layer = layer0;
            for (s32 x = x0; x <= x1; x++) {
                TRY_CELL
                error += dz;
                if (error >= 0) {
                    cells[0] += width;
                    cells[1] += width;
                    error -= dx;
                }
                cells[0]++;
                cells[1]++;
            }
        } else {
            layer = layer0;
            for (s32 x = x0; x <= x1; x++) {
                TRY_CELL
                error -= dz;
                if (error >= 0) {
                    cells[0] -= width;
                    cells[1] -= width;
                    error -= dx;
                }
                cells[0]++;
                cells[1]++;
            }
        }
    } else {
        s32 error = -(adz >> 1);
        if (dz >= 0) {
            layer = layer0;
            for (s32 z = z0; z <= z1; z++) {
                TRY_CELL
                error += dx;
                if (error >= 0) {
                    cells[0]++;
                    cells[1]++;
                    error -= dz;
                }
                cells[0] += width;
                cells[1] += width;
            }
        } else {
            layer = layer0;
            for (s32 z = z0; z1 <= z; z--) {
                TRY_CELL
                error += dx;
                if (error >= 0) {
                    cells[0]++;
                    cells[1]++;
                    error += dz;
                }
                cells[0] -= width;
                cells[1] -= width;
            }
        }
    }
#undef TRY_CELL
    if (*out_x != -1 && *out_z != -1 && *out_layer != -1)
        return true;
    return false;
}

// A blocked goal is moved towards the start. The goal's layer is passed for both ends.
void Pathfinder_ValidateCollisionTile(s32 *x, s32 *z, s32 *layer, s32 from_x, s32 from_z, s32 from_layer)
{
    Terrain *terrain = CSceneManager::GetInstance()->world->terrain;
    if (terrain->blocked[*layer][*z * terrain->width + *x] > 10) {
        s32 free_x = 0, free_z = 0, free_layer = 0;
        if (Pathfinder_FirstValidPoint(*x, *z, *layer, from_x, from_z, *layer, &free_x, &free_z, &free_layer)) {
            *x = free_x;
            *z = free_z;
            *layer = free_layer;
        }
    }
}

// Is the straight line free? With ramps it may change layer on the way.
s32 Pathfinder_IsWalkable(s32 x0, s32 z0, s32 layer0, s32 x1, s32 z1, s32 layer1, u8 ramps)
{
    Terrain *terrain = CSceneManager::GetInstance()->world->terrain;
    s8 **blocked = (s8 **)terrain->blocked;
    s32 cells_x = terrain->cells_x, width = terrain->width, cells_z = terrain->cells_z;
    if (x0 < 0 || z0 < 0 || x1 < 0 || z1 < 0 || x0 >= terrain->cells_x || z0 >= terrain->cells_z || x1 >= terrain->cells_x || z1 >= terrain->cells_z ||
        layer0 < 0 || layer0 > 1 || layer1 < 0 || layer1 > 1 || (!ramps && layer0 != layer1))
        return 0;
    if (x0 > x1) {
        s32 t = x0;
        x0 = x1;
        x1 = t;
        t = z0;
        z0 = z1;
        z1 = t;
        layer0 = layer1;
    }
    s32 dx = x1 - x0, dz = z1 - z0;
    s32 adz = dz < 0 ? -dz : dz;
    u8 *cells[2];
    PMemSet(cells, 0, sizeof(cells));
    for (s32 i = 0; i < 2; i++) {
        cells[i] = (u8 *)blocked[i] + width * z0;
        cells[i] += x0;
    }
// The number of names in here counts: with fewer, Pathfinder_BuildPath compares in another order.
#define TEST_CELL                                       \
    u8 cell = *cells[layer];                            \
    bool open = cell <= 10;                             \
    if (!open)                                          \
        return 0;                                       \
    if (ramps) {                                        \
        if (layer <= 0) {                               \
            bool ramp = *cells[layer + 1] == 4;         \
            if (ramp)                                   \
                layer++;                                \
        } else {                                        \
            bool ramp = cell == 4;                      \
            if (ramp)                                   \
                layer--;                                \
        }                                               \
    }
    if (dx >= adz) {
        s32 error = -(dx >> 1);
        if (dz >= 0) {
            s32 layer = layer0;
            for (s32 x = x0; x <= x1; x++) {
                TEST_CELL
                error += dz;
                if (error >= 0) {
                    cells[0] += width;
                    cells[1] += width;
                    error -= dx;
                }
                cells[0]++;
                cells[1]++;
            }
        } else {
            s32 layer = layer0;
            for (s32 x = x0; x <= x1; x++) {
                TEST_CELL
                error -= dz;
                if (error >= 0) {
                    cells[0] -= width;
                    cells[1] -= width;
                    error -= dx;
                }
                cells[0]++;
                cells[1]++;
            }
        }
    } else {
        s32 error = -(adz >> 1);
        if (dz >= 0) {
            s32 layer = layer0;
            for (s32 z = z0; z <= z1; z++) {
                TEST_CELL
                error += dx;
                if (error >= 0) {
                    cells[0]++;
                    cells[1]++;
                    error -= dz;
                }
                cells[0] += width;
                cells[1] += width;
            }
        } else {
            s32 layer = layer0;
            for (s32 z = z0; z >= z1; z--) {
                TEST_CELL
                error += dx;
                if (error >= 0) {
                    cells[0]++;
                    cells[1]++;
                    error += dz;
                }
                cells[0] -= width;
                cells[1] -= width;
            }
        }
    }
#undef TEST_CELL
    return 1;
}

bool Pathfinder_IsZoneWalkable(s32 x0, s32 z0, s32 layer0, s32 x1, s32 z1, s32 layer1)
{
    return Pathfinder_IsWalkable(x0, z0, layer0, x1, z1, layer1, 0);
}

// Drops the points of a path (three words each) that can be walked past in a straight line.
void Pathfinder_AdjustPath(s32 *points, s32 *length)
{
    if (*length <= 6)
        return;
    s32 x = points[0], z = points[1], layer = points[2];
    s32 anchor = 0;
    for (s32 i = 6; i < *length; i += 3) {
        if (Pathfinder_IsZoneWalkable(x, z, layer, points[i], points[i + 1], points[i + 2])) {
            if (i + 3 == *length && anchor + 3 < i) {
                points[anchor + 3] = points[i];
                points[anchor + 4] = points[i + 1];
                points[anchor + 5] = points[i + 2];
                *length -= i - (anchor + 3);
            }
        } else {
            s32 next = anchor + 3;
            s32 last = i - 3;
            if (next < last) {
                s32 *to = points;
                to += anchor;
                to += 3;
                for (s32 from = last; from < *length; from++, to++)
                    *to = points[from];
                *length -= last - next;
                i = anchor + 6;
            }
            anchor = next;
            x = points[anchor];
            z = points[anchor + 1];
            layer = points[anchor + 2];
        }
    }
}

// Follows the parents back from a node, keeping only the turns.
void Pathfinder_BuildPath(CPathfinderNodeFields *node, bool found)
{
    s32 step_x = 0, step_z = 0, count = 0, step_layer = 0;
    s32 width = CSceneManager::GetInstance()->world->terrain->width;
    if (found)
        g_PathRequests[g_PathRead] = PATH_FOUND;
    else
        g_PathRequests[g_PathRead] = PATH_PARTIAL;
    g_PathSearching = false;
    s32 points[3600];
    PMemSet(points, 0, sizeof(points));
    CPathfinderNodeFields *at = node;
    while (at) {
        s32 x = at->cell % width, z = at->cell / width;
        points[count] = x;
        points[count + 1] = z;
        points[count + 2] = at->layer;
        if (count == 3) {
            step_x = x - points[0];
            step_z = z - points[1];
            step_layer = at->layer - points[2];
        } else if (count > 3) {
            s32 new_x = x - points[count - 3], new_z = z - points[count - 2];
            s32 new_layer = at->layer - points[count - 1];
            if (new_x == step_x && new_z == step_z && step_layer == new_layer) {
                points[count - 3] = x;
                points[count - 2] = z;
                points[count - 1] = at->layer;
                count -= 3;
            } else {
                step_x = new_x;
                step_z = new_z;
                step_layer = new_layer;
            }
        }
        count += 3;
        at = at->parent;
    }
    g_PathRequests[g_PathRead + REQ_LENGTH] = count;
    Pathfinder_AdjustPath(points, &g_PathRequests[g_PathRead + REQ_LENGTH]);
    PMemCopy(g_PathResults[g_PathRead / PATH_WORDS], points, g_PathRequests[g_PathRead + REQ_LENGTH] * 4);
}

void Pathfinder_AStar_Reset()
{
    Terrain *terrain = CSceneManager::GetInstance()->world->terrain;
    u16 width = terrain->width, height = terrain->cells_z;
    while (g_PathOpen->count)
        g_PathOpen->DeQ();
    PMemSet(g_PathClosed[0], 0, height * width * 4);
    PMemSet(g_PathClosed[1], 0, height * width * 4);
    g_PathNodeCount = 0;
    g_PathBest = g_PathNoNode;
    PMemSet(g_PathNodeAt[0], 0, height * width * 4);
    PMemSet(g_PathNodeAt[1], 0, height * width * 4);
}

// Version 1 saves have 50 requests, not 65.
void Pathfinder_RestoreFromSave(CStream *stream, s32 version)
{
    s32 size = 0;
    stream->Read(&size, 4);
    u8 buffer[4096];
    stream->Read(buffer, size);
    if (version == 1) {
        PMemCopy(g_PathRequests, buffer, 50 * PATH_WORDS * 4);
        PMemCopy(&g_PathRead, buffer + 50 * PATH_WORDS * 4, 4);
        PMemCopy(&g_PathWrite, buffer + 50 * PATH_WORDS * 4 + 4, 4);
        stream->Read(g_PathResults, 50 * PATH_WORDS * PATH_POINTS * 4);
    } else {
        PMemCopy(g_PathRequests, buffer, sizeof(g_PathRequests));
        PMemCopy(&g_PathRead, buffer + sizeof(g_PathRequests), 4);
        PMemCopy(&g_PathWrite, buffer + sizeof(g_PathRequests) + 4, 4);
        stream->Read(g_PathResults, sizeof(g_PathResults));
    }
    // A search that was running is started again. As in the game, the request is looked for at 13 times its place.
    if (g_PathRequests[g_PathRead * PATH_WORDS] == PATH_SEARCHING) {
        g_PathRequests[g_PathRead * PATH_WORDS] = PATH_QUEUED;
        if (version == 1)
            g_PathRead = (g_PathRead + (50 - 1) * PATH_WORDS) % (50 * PATH_WORDS);
        else
            g_PathRead = (g_PathRead + PATH_RING - PATH_WORDS) % PATH_RING;
    }
    g_PathSearching = false;
    Pathfinder_AStar_Reset();
}

CIdxPriorityQueue::CIdxPriorityQueue(Compare compare_with, s32 size, s32 more)
    : CPriorityQueue<CPathfinderNodeFields *>(compare_with, size, more)
{
}

void Pathfinder_Shutdown()
{
    delete[] g_PathClosed[0];
    g_PathClosed[0] = 0;
    delete[] g_PathClosed[1];
    g_PathClosed[1] = 0;
    if (g_PathOpen) {
        delete g_PathOpen;
        g_PathOpen = 0;
    }
    delete[] g_PathNodeAt[0];
    g_PathNodeAt[0] = 0;
    delete[] g_PathNodeAt[1];
    g_PathNodeAt[1] = 0;
    g_PathBest = 0;
    if (g_PathNoNode) {
        delete g_PathNoNode;
        g_PathNoNode = 0;
    }
    g_PathRead = 0;
    g_PathWrite = 0;
    g_PathSearching = false;
}

CIdxPriorityQueue::~CIdxPriorityQueue()
{
}

void Pathfinder_Init()
{
    Terrain *terrain = CSceneManager::GetInstance()->world->terrain;
    s32 width = terrain->width, height = terrain->cells_z;
    PMemSet(g_PathRequests, 0, sizeof(g_PathRequests));
    g_PathRead = 0;
    g_PathWrite = 0;
    PMemSet(g_PathResults, 0, sizeof(g_PathResults));
    g_PathSearching = false;
    s32 size = width * height * 4;
    g_PathClosed[0] = new s32[width * height];
    PMemSet(g_PathClosed[0], 0, size);
    g_PathClosed[1] = new s32[width * height];
    PMemSet(g_PathClosed[1], 0, size);
    g_PathNodeCount = 0;
    g_PathNodeAt[0] = new CPathfinderNodeFields *[width * height];
    PMemSet(g_PathNodeAt[0], 0, size);
    g_PathNodeAt[1] = new CPathfinderNodeFields *[width * height];
    PMemSet(g_PathNodeAt[1], 0, size);
    g_PathOpen = new CIdxPriorityQueue(HCompare, 1000, 100);
    g_PathStartX = 0;
    g_PathStartZ = 0;
    g_PathStartCell = 0;
    g_PathStartLayer = 0;
    g_PathGoalX = 0;
    g_PathGoalZ = 0;
    g_PathGoalCell = 0;
    g_PathGoalLayer = 0;
    g_PathBest = g_PathNoNode = new CPathfinderNodeFields(-1, 0, 0x7fffffff, 0x7fffffff, 0);
}

// Gives a path as fixed-point positions, goal first, at most `max` words.
s32 Pathfinder_CopyOutPath(s32 index, s32 *out, s32 max)
{
    Terrain *terrain = CSceneManager::GetInstance()->world->terrain;
    s32 slot = index / PATH_WORDS;
    s32 length = g_PathRequests[index + REQ_LENGTH];
    s32 state = g_PathRequests[index];
    if (length <= 6 && state == PATH_FOUND) {
        out[0] = g_PathRequests[index + REQ_TO_X];
        out[1] = g_PathRequests[index + REQ_TO_Z];
        out[2] = g_PathRequests[index + REQ_TO_LAYER];
        out[3] = g_PathRequests[index + REQ_X];
        out[4] = g_PathRequests[index + REQ_Z];
        out[5] = g_PathRequests[index + REQ_LAYER];
        return 3;
    }

    s32 *path = g_PathResults[slot];
    s32 n = 0;
    for (s32 i = length > max ? length - max : 0; i < length; i++, n++) {
        if (n % 3 == 2)
            out[n] = path[i];
        else
            out[n] = FixMul((fixed)(((float)path[i] + 0.5f) * 65536.0f), terrain->cell_size);
    }
    if (g_PathRequests[index] == PATH_FOUND) {
        if (length <= max) {
            out[0] = g_PathRequests[index + REQ_TO_X];
            out[1] = g_PathRequests[index + REQ_TO_Z];
            out[2] = g_PathRequests[index + REQ_TO_LAYER];
        }
    }
    if (length > max) {
        out[max - 3] = g_PathRequests[index + REQ_X];
        out[max - 2] = g_PathRequests[index + REQ_Z];
        out[max - 1] = g_PathRequests[index + REQ_LAYER];
    } else {
        out[length - 3] = g_PathRequests[index + REQ_X];
        out[length - 2] = g_PathRequests[index + REQ_Z];
        out[length - 1] = g_PathRequests[index + REQ_LAYER];
    }
    return n - 3;
}

CPathfinderNodeFields *Pathfinder_AddNodeData(s32 cell, s32 layer, s32 total, s32 estimate, CPathfinderNodeFields *parent)
{
    if (g_PathNodeCount >= PATH_NODES) {
        g_PathSearching = false;
        Pathfinder_AStar_Reset();
        return 0;
    }
    CPathfinderNodeFields *node = &g_PathNodes[g_PathNodeCount];
    node->cell = cell;
    node->layer = layer;
    node->total = total;
    node->estimate = estimate;
    node->parent = parent;
    node->index = -1;
    g_PathNodeAt[layer][cell] = node;
    g_PathNodeCount++;
    return g_PathNodeAt[layer][cell];
}

// One slice of the search: 20 ms, or 2 s while a cinematic is skipped.
void Pathfinder_AStar_MainLoop()
{
    PTicker ticker;
    s32 last = ticker();
    s32 now = ticker();
    s32 budget = g_CinematicSkipFast ? 2000 : 20;
    CPathfinderNodeFields *node;
    s32 cost, x;
    Terrain *terrain = CSceneManager::GetInstance()->world->terrain;
    s32 cells_x = terrain->cells_x;
    s32 width = terrain->width;
    s32 cells_z = terrain->cells_z;
    while (g_PathSearching) {
        now = ticker();
        budget -= now - last;
        if (budget < 0)
            break;
        if (!g_PathOpen->count) {
            Pathfinder_BuildPath(g_PathBest, false);
            break;
        }
        node = g_PathOpen->DeQ();
        if (node->estimate < g_PathBest->estimate ||
            (node->estimate == g_PathBest->estimate && node->total < g_PathBest->total))
            g_PathBest = node;
        g_PathClosed[node->layer][node->cell] = 1;
        if (node->cell == g_PathGoalCell && node->layer == g_PathGoalLayer) {
            Pathfinder_BuildPath(node, true);
            break;
        }
        s32 layer = node->layer;
        s32 cell = node->cell;
        cost = node->total - node->estimate;
        x = cell % width;
        for (s32 l = 0; l < 2; l++) {
            s32 next = cell - width - 1;
            for (s32 dz = -1; dz < 2; dz++) {
                for (s32 dx = -1; dx < 2; dx++, next++) {
                    if (dx == 0 && dz == 0 && layer == l)
                        continue;
                    s32 nx = x + dx, nz = cell / width + dz;
                    if (nx < 0 || nz < 0)
                        continue;
                    if (nx >= cells_x)
                        continue;
                    if (nz >= cells_z)
                        continue;
                    if (g_PathClosed[l][next] == 1)
                        continue;
                    if (Pathfinder_HasCollision(nx, l, nz, layer))
                        continue;
                    s32 total;
                    if (dx == 0 || dz == 0)
                        total = cost + 5;
                    else
                        total = cost + 7;
                    if (l != layer)
                        total++;
                    s32 az = Abs(nz - g_PathGoalZ), ax = Abs(nx - g_PathGoalX);
                    s32 far = ax;
                    if (ax < az)
                        far = az;
                    s32 estimate = far * 8;
                    CPathfinderNodeFields *old = g_PathNodeAt[l][next];
                    if (old) {
                        if (old->total > total + estimate) {
                            g_PathOpen->RemoveAt(old->index);
                            old->total = total + estimate;
                            old->estimate = estimate;
                            old->parent = node;
                            g_PathOpen->Push(old);
                        }
                    } else {
                        CPathfinderNodeFields *added = Pathfinder_AddNodeData(next, l, total + estimate, estimate, node);
                        if (added)
                            g_PathOpen->Push(added);
                    }
                }
                next += width - 3;
            }
        }
        last = now;
    }
    if (!g_PathSearching)
        Pathfinder_AStar_Reset();
}

void Pathfinder_AStar_Start()
{
    g_PathSearching = true;
    CPathfinderNodeFields *start = Pathfinder_AddNodeData(g_PathStartCell, g_PathStartLayer, 0x7fffff00, 0x7fffff00, 0);
    g_PathOpen->Push(start);
}

void Pathfinder_InitRequest(s32 index)
{
    s32 goal;
    Terrain *terrain = CSceneManager::GetInstance()->world->terrain;
    s32 width = terrain->width;
    g_PathRequests[index] = PATH_SEARCHING;
    g_PathStartX = g_PathRequests[index + REQ_CELL_X];
    g_PathStartZ = g_PathRequests[index + REQ_CELL_Z];
    g_PathStartCell = width * g_PathStartZ + g_PathStartX;
    g_PathStartLayer = g_PathRequests[index + REQ_LAYER];
    g_PathGoalX = g_PathRequests[index + REQ_TO_CELL_X];
    g_PathGoalZ = g_PathRequests[index + REQ_TO_CELL_Z];
    g_PathGoalLayer = g_PathRequests[index + REQ_TO_CELL_LAYER];
    Pathfinder_ValidateCollisionTile(&g_PathGoalX, &g_PathGoalZ, &g_PathGoalLayer, g_PathStartX, g_PathStartZ, g_PathStartLayer);
    g_PathGoalCell = goal = g_PathGoalZ * width + g_PathGoalX;
    g_PathRequests[index + REQ_TO_LAYER] = g_PathGoalLayer;
    if (g_PathGoalX != g_PathRequests[index + REQ_TO_CELL_X] || g_PathGoalZ != g_PathRequests[index + REQ_TO_CELL_Z]) {
        g_PathRequests[index + REQ_TO_X] =
            FixMul(IntToFix(g_PathGoalX), terrain->cell_size) + FixMul(terrain->cell_size, FIXED(0.5));
        g_PathRequests[index + REQ_TO_Z] =
            FixMul(IntToFix(g_PathGoalZ), terrain->cell_size) + FixMul(terrain->cell_size, FIXED(0.5));
    }
    if (terrain->blocked[g_PathStartLayer][g_PathStartZ * width + g_PathStartX] > 10)
        g_PathRequests[index] = PATH_FOUND;
    else if (goal == g_PathStartCell)
        g_PathRequests[index] = PATH_FOUND;
    else
        Pathfinder_AStar_Start();
}

void Pathfinder_Update()
{
    if (g_PathSearching) {
        Pathfinder_AStar_MainLoop();
        return;
    }
    if (g_PathRead != g_PathWrite) {
        do
            g_PathRead = (g_PathRead + PATH_WORDS) % PATH_RING;
        while (g_PathRequests[g_PathRead] == PATH_CANCELLED && g_PathRead != g_PathWrite);
        if (g_PathRequests[g_PathRead] != PATH_CANCELLED)
            Pathfinder_InitRequest(g_PathRead);
    }
}

void Pathfinder_AbortPath(s32 index)
{
    if (g_PathRequests[index] == PATH_SEARCHING) {
        g_PathSearching = false;
        Pathfinder_AStar_Reset();
    }
    g_PathRequests[index] = PATH_CANCELLED;
}

s32 Pathfinder_UpdatePathData(s32 index, fixed x, fixed z, s32 layer, fixed to_x, fixed to_z, s32 to_layer)
{
    Terrain *terrain = CSceneManager::GetInstance()->world->terrain;
    if (g_PathRequests[index] != PATH_QUEUED) {
        Pathfinder_AbortPath(index);
        return Pathfinder_RequestPath(x, z, layer, to_x, to_z, to_layer);
    }
    SetRequest(index, x, z, layer, to_x, to_z, to_layer, terrain);
    return index;
}
