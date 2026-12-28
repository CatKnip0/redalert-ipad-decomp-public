// The ground: terrain, patches, fog and the scene node that draws them. One source file in the original.
#include "terrain.h"
#include "vector_inline.h"


static const s32 g_ZoneReach[2] = { 5, 2 };    // the second: the margin kept around it
static const s32 g_ZoneCell[2] = { 1, 2 };     // the cell value each zone paints
static const s32 g_CollisionPalette[16] = {
    0x0000ff00, 0x00ffff00, 0x00ff8000, 0x0000ffff, 0x00000080, 1, 1, 1, 1, 1, 1,
    0x00ff0000, 0x00ff00ff, 0x000000ff, 1, 1 };

u32 Utils_RgbToAbgr(u32 colour, u32 alpha);
s32 CTerrainEOS_GetIndexInCollisionColors(Terrain *terrain, s32 colour);
PFloat3 CrossProductFloat(const PFloat3 &a, const PFloat3 &b);
u32 Utils_CombineColors(u32 a, u32 b, u8 weight);
void CTerrainEOS_EraseCreepZone(Terrain *terrain, s32 x0, s32 x1, s32 z0, s32 z1, s32 reach);
static inline PFloat3 SubFloat(const PFloat3 &a, const PFloat3 &b)
{
    PFloat3 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    return r;
}

void CTerrainEOS_ApplyCreepZone(Terrain *terrain, s32 x0, s32 x1, s32 z0, s32 z1, s32 reach);

#define ALPHA_FOGGED 0xae

PVector3 Vec16_16_Scale(const PVector3 &v, fixed by);

CEntity *g_DrawList[1658];
s32 g_DrawListKeys[1658];
s32 g_DrawListCount;
s32 g_DrawListTexture;

void Terrain_RebuildChunkUnits(CTerrainPatch *patch)
{
    patch->RemAllUnits();
}

void CTerrainPatch::RemAllUnits()
{
    s32 count = viewers.getLength();
    for (s32 i = 0; i < count; i++)
        viewers[i]->CheckEmpty();
}

void Terrain::GenerateSmFOW(u16 *out)
{
    s32 x, z, at = 0;
    for (x = 0; x < fog_nx - 4; x += 4)
        for (z = 0; z < fog_nz - 4; z += 4) {
            s32 cell = fog_nz * x + z;
            out[at++] = cell;
            cell &= 0xffff;
            out[at++] = cell + 4;
            out[at++] = cell + (fog_nz << 2);
            out[at++] = cell + (fog_nz << 2);
            out[at++] = cell + 4;
            out[at++] = cell + (fog_nz << 2) + 4;
        }
}

void Terrain::GenerateFOWRec(u16 *out, s32 at, s32 nx, s32 nz, s32 x, s32 z)
{
    if (nz > 2 && nx > 2 && !(nx & 1) && !(nz & 1)) {
        s32 hz = nz / 2, hx = nx / 2;
        GenerateFOWRec(out, at, hx, hz, x, z);
        GenerateFOWRec(out, at + hz * hx * 6, hx, hz, x, z + hz);
        GenerateFOWRec(out, at + hz * hx * 12, hx, hz, x + hx, z);
        GenerateFOWRec(out, at + hz * hx * 18, hx, hz, x + hx, z + hz);
    } else {
        s32 n = at;
        for (s32 i = x; i < x + nx; i++)
            for (s32 j = z; j < z + nz; j++) {
                s32 cell = fog_nz * i + j;
                if (!((i + j) & 1)) {
                    u16 v = cell;
                    out[n++] = v;
                    out[n++] = v + fog_nz;
                    out[n++] = v + 1;
                    out[n++] = v + fog_nz;
                    out[n++] = v + fog_nz + 1;
                    out[n++] = v + 1;
                } else {
                    u16 v = cell;
                    out[n++] = v;
                    out[n++] = v + fog_nz;
                    out[n++] = v + fog_nz + 1;
                    out[n++] = v;
                    out[n++] = v + fog_nz + 1;
                    out[n++] = v + 1;
                }
            }
    }
}



s32 CTerrainEOS_IsInTerrain(Terrain *terrain, fixed z0, fixed x0, fixed z1, fixed x1)
{
    if ((z0 | x0) >= 0 && FixToInt(FixDiv(x1, terrain->patch_size)) < terrain->patches_x)
        return FixToInt(FixDiv(z1, terrain->patch_size)) < terrain->patches_z;
    return 0;
}

CTerrainPatch *Terrain::GetSectorPointer(const PVector3 *at)
{
    if (at->x >= 0 && at->z >= 0) {
        s32 x = FixToInt(FixDiv(at->x, patch_size));
        if (x < patches_x) {
            s32 z = FixToInt(FixDiv(at->z, patch_size));
            if (z < patches_z)
                return &patches[patches_z * x + z];
        }
    }
    return 0;
}

CTerrainPatch *Terrain::GetPatch(s32 x, s32 z)     // cells
{
    if (x < 0 || z < 0)
        return 0;
    s32 px = FixDiv(x, patch_size);
    if (px < patches_x) {
        s32 pz = FixDiv(z, patch_size);
        if (pz < patches_z)
            return &patches[patches_z * px + pz];
    }
    return 0;
}

u8 Terrain::RayHit(const PVector3 &from, const PVector3 &direction, s32 a, u32 mask, PickHit *hit)
{
    s32 found = 0;
    if (mask & 1) {
        for (s32 i = 0; i < visible_count; i++)
            if (visible[i]->RayHit(from, direction, a, mask, hit))
                found = true;
    } else {
        for (s32 i = 0; i < patch_count; i++)
            if (patches[i].RayHit(from, direction, a, mask, hit))
                found = true;
    }
    return found;
}

s32 CTerrainEOS_GetIndexInCollisionColors(Terrain *terrain, s32 colour)
{
    s32 i;
    for (i = 0; i < 16; i++)
        if (g_CollisionPalette[i] == colour)
            return i;
    return -1;
}

void Terrain::FillColorBuffers(CTerrainPatch *patch, u32 cell, u32 vertex)
{
    u32 colour = 0;
    for (s32 i = 0; i < 2; i++) {
        u32 c = patch->layer_colours[i][vertex] = Utils_RgbToAbgr(g_CollisionPalette[grid[i][cell]], 255);
        if (i == 0)
            colour = c;
    }
    u32 *lit = patch->lit, *shown = patch->shown;
    if (zone_refs[0][cell] == 0)
        shown[vertex] = lit[vertex];
    else
        shown[vertex] = Utils_CombineColors(colour, lit[vertex], 64);
}

void Terrain::UpdateColorBuffers(fixed x, fixed z)
{
    if (x < 0 || z < 0)
        return;
    s32 px = FixToInt(FixDiv(x, patch_size));
    if (px >= patches_x)
        return;
    s32 pz = FixToInt(FixDiv(z, patch_size));
    if (pz >= patches_z)
        return;
    CTerrainPatch *patch = &patches[patches_z * px + pz];
    s32 cx = FixToInt(FixDiv(x - patch->origin.x, cell_size));
    s32 cz = FixToInt(FixDiv(z - patch->origin.z, cell_size));
    FillColorBuffers(patch, width * FixToInt(z) + FixToInt(x),
                   (cz & 3) + 1 + (cx & 3) * 5 + (per_patch * (cz >> 2) + (cx >> 2)) * 25);
}

void CTerrainEOS_SetCollisionBoundaries(Terrain *terrain)
{
    bool found = false;
    for (u32 z = 0; z < terrain->cells_z; z++)
        for (u32 x = 0; x < terrain->cells_x; x++)
            if (terrain->grid[0][x + terrain->width * z] == 13) {
                if (!found) {
                    found = true;
                    terrain->play_x0 = x;
                    terrain->play_z0 = z;
                }
                terrain->play_x1 = x;
                terrain->play_z1 = z;
            }
}

// despite the name: true when no cell of the box is blocked
s32 CTerrainEOS_IsFreeForBuildingForAI(Terrain *terrain, s32 x0, s32 x1, s32 z0, s32 z1)
{
    z0 = z0 < 0 ? 0 : z0;
    x0 = x0 < 0 ? 0 : x0;
    if (x1 >= terrain->cells_x)
        x1 = terrain->cells_x - 1;
    if (terrain->cells_z <= z1)
        z1 = terrain->cells_z - 1;
    for (s32 x = x0; x1 >= x; x++)
        for (s32 z = z0; z <= z1; z++)
            if (terrain->grid[0][x + terrain->width * z] > 10)
                return 0;
    return 1;
}

bool CTerrainEOS_IsFreeForBuildingForPlayer(Terrain *terrain, s32 type, s32 x, s32 z)
{
    if (type == 2) {
        s32 cell = terrain->width * z + x;
        if (terrain->grid[0][cell] == 1)
            return terrain->grid_loaded[cell] == 3;
    } else {
        s32 cell = terrain->width * z + x;
        if (terrain->grid[0][cell] == 1)
            return terrain->grid_loaded[cell] != 3;
    }
    return false;
}

void CTerrainEOS_ApplyCreepZone(Terrain *terrain, s32 x0, s32 x1, s32 z0, s32 z1, s32 reach)
{
    s32 px0 = terrain->play_x0, pz0 = terrain->play_z0, px1 = terrain->play_x1, pz1 = terrain->play_z1;
    for (s32 k = 0; k != 2; k++) {
        s32 r = g_ZoneReach[k];
        if (k == 0)
            r = reach;
        s32 ax = x0 - r, bx = r + x1, az = z0 - r, bz = r + z1;
        if (ax < px0)
            ax = px0;
        if (az < pz0)
            az = pz0;
        if (bx > px1)
            bx = px1;
        if (bz > pz1)
            bz = pz1;
        for (s32 x = ax; x <= bx; x++)
            for (s32 z = az; z <= bz; z++) {
                s32 cell = terrain->width * z + x;
                if (terrain->grid[0][cell] == g_ZoneCell[k] - 1 || (k == 0 && terrain->grid[0][cell] == 3)) {
                    terrain->zone_refs[k][cell] = 1;
                    cell = terrain->width * z + x;
                    terrain->grid[0][cell] = g_ZoneCell[k];
                } else {
                    terrain->zone_refs[k][cell]++;
                }
                terrain->UpdateColorBuffers(IntToFix(x), IntToFix(z));
            }
    }
}

void CTerrainEOS_EraseCreepZone(Terrain *terrain, s32 x0, s32 x1, s32 z0, s32 z1, s32 reach)
{
    s32 px0 = terrain->play_x0, pz0 = terrain->play_z0, px1 = terrain->play_x1, pz1 = terrain->play_z1;
    for (s32 k = 1; k >= 0; k--) {
        s32 r = g_ZoneReach[k];
        if (k == 0)
            r = reach;
        s32 ax = x0 - r, bx = r + x1, az = z0 - r, bz = r + z1;
        if (ax < px0)
            ax = px0;
        if (az < pz0)
            az = pz0;
        if (bx > px1)
            bx = px1;
        if (bz > pz1)
            bz = pz1;
        for (s32 x = ax; x <= bx; x++)
            for (s32 z = az; z <= bz; z++) {
                s32 cell = terrain->width * z + x;
                u8 have = terrain->grid[0][cell];
                if (have == g_ZoneCell[k]) {
                    terrain->zone_refs[k][cell]--;
                    cell = terrain->width * z + x;
                    if (terrain->zone_refs[k][cell] == 0)
                        if (k == 0)
                            terrain->grid[0][cell] = terrain->grid_loaded[cell];
                        else
                            terrain->grid[0][cell] = have - 1;
                } else {
                    terrain->zone_refs[k][cell]--;
                }
                terrain->UpdateColorBuffers(IntToFix(x), IntToFix(z));
            }
    }
}

void Terrain::PutColorInConstructionColorBuffer(const PVector3 *at, u32 colour)
{
    if (at->x < 0 || at->z < 0)
        return;
    s32 px = FixToInt(FixDiv(at->x, patch_size));
    if (px >= patches_x)
        return;
    s32 pz = FixToInt(FixDiv(at->z, patch_size));
    if (pz >= patches_z)
        return;
    CTerrainPatch *patch = &patches[patches_z * px + pz];
    s32 cx = FixToInt(FixDiv(at->x - patch->origin.x, cell_size));
    s32 cz = FixToInt(FixDiv(at->z - patch->origin.z, cell_size));
    s32 v = (cz & 3) + 1;
    v += (cx & 3) * 5;
    v += (per_patch * (cz >> 2) + (cx >> 2)) * 25;
    v <<= 2;                                // now in bytes
    *(u32 *)((u8 *)patch->shown + v) = colour;
}

static inline bool InsideEdges(const s32 *a, const s32 *b, const s32 *c, s32 x, s32 z)
{
    for (s32 e = 0; e < 4; e++)
        if (a[e] * x + b[e] * z + c[e] <= 0)
            return false;
    return true;
}

void CTerrainEOS_ColorateCollisionMap(Terrain *terrain, u8 *mask, const PVector3 *corners, u8 value, bool redraw)
{
    s32 min_x = corners[0].x, max_x = corners[0].x, min_z = corners[0].z, max_z = corners[0].z;
    for (s32 i = 1; i < 4; i++) {
        if (min_x >= corners[i].x)
            min_x = corners[i].x;
        if (max_x < corners[i].x)
            max_x = corners[i].x;
        if (min_z >= corners[i].z)
            min_z = corners[i].z;
        if (max_z < corners[i].z)
            max_z = corners[i].z;
    }
    s32 a[4], b[4], c[4];
    for (s32 i = 0; i < 4; i++) {
        s32 j = (i + 1) & 3;
        a[i] = corners[j].z - corners[i].z;
        b[i] = corners[i].x - corners[j].x;
        c[i] = corners[i].z * corners[j].x - corners[j].z * corners[i].x;
        s32 k = (i + 2) & 3;
        if (corners[k].x * a[i] + corners[k].z * b[i] + c[i] < 0) {
            a[i] = -a[i];
            b[i] = -b[i];
            c[i] = -c[i];
        }
    }
    for (s32 z = min_z; z <= max_z; z++)
        for (s32 x = min_x; x <= max_x; x++) {
            if (InsideEdges(a, b, c, x, z)) {
                mask[terrain->width * z + x] = value;
                if (redraw)
                    terrain->UpdateColorBuffers(IntToFix(x), IntToFix(z));
            }
        }
}

void CTerrainEOS_DrawCollisionLine(Terrain *terrain, u8 *mask, s32 x0, s32 z0, s32 x1, s32 z1, u8 value, bool redraw)
{
    if (x0 > x1) {
        s32 t = x0;
        x0 = x1;
        x1 = t;
        t = z0;
        z0 = z1;
        z1 = t;
    }
    s32 dx = x1 - x0, dz = z1 - z0;
    s32 adz = __builtin_abs(dz);
    u8 *at = mask + terrain->width * z0 + x0;
    if (dx >= adz) {
        s32 error = -(dx >> 1);
        if (dz >= 0) {
            s32 z = z0;
            for (s32 x = x0; x <= x1; x++) {
                error += dz;
                *at = value;
                if (redraw)
                    terrain->UpdateColorBuffers(IntToFix(x), IntToFix(z));
                if (error >= 0) {
                    z++;
                    at += terrain->width;
                    error -= dx;
                }
                at++;
            }
        } else {
            s32 z = z0;
            for (s32 x = x0; x <= x1; x++) {
                error -= dz;
                *at = value;
                if (redraw)
                    terrain->UpdateColorBuffers(IntToFix(x), IntToFix(z));
                if (error >= 0) {
                    z--;
                    at -= terrain->width;
                    error -= dx;
                }
                at++;
            }
        }
    } else {
        s32 error = -(adz >> 1);
        if (dz >= 0) {
            s32 x = x0;
            for (s32 z = z0; z <= z1; z++) {
                *at = value;
                error += dx;
                if (redraw)
                    terrain->UpdateColorBuffers(IntToFix(x), IntToFix(z));
                if (error >= 0) {
                    at++;
                    error -= dz;
                    x++;
                }
                at += terrain->width;
            }
        } else {
            s32 x = x0;
            for (s32 z = z0; z >= z1; z--) {
                *at = value;
                error += dx;
                if (redraw)
                    terrain->UpdateColorBuffers(IntToFix(x), IntToFix(z));
                if (error >= 0) {
                    at++;
                    error += dz;
                    x++;
                }
                at -= terrain->width;
            }
        }
    }
}

bool CTerrainEOS_CheckWithinCollisionBoundary(Terrain *terrain, s32 x, s32 z, s32 margin_x, s32 margin_z)
{
    if (x >= margin_x + terrain->play_x0 && x < terrain->play_x1 - margin_x && z >= margin_z + terrain->play_z0
        && z < terrain->play_z1 - margin_z)
        return true;
    return false;
}

// whether the fog lies over all four fog points around a place
bool Terrain::IsInFOW(fixed x, fixed z)
{
    s32 gx = FixToInt(FixDiv(x, IntToFix(fog_spacing)));
    if (gx > 0) {
        s32 gz = FixToInt(FixDiv(z, IntToFix(fog_spacing)));
        if (gz > 0 && gx < fog_nx - 1 && gz < fog_nz - 1) {
            s32 i = fog_nz * gx + gz;
            const u8 *alpha = fog_colours + 3;
            if (alpha[i * 4] == ALPHA_FOGGED) {
                i--;
                if (alpha[i * 4] == ALPHA_FOGGED) {
                    i -= fog_nz;
                    if (alpha[i * 4] == ALPHA_FOGGED)
                        return alpha[(i + 1) * 4] == ALPHA_FOGGED;
                }
            }
        }
    }
    return false;
}

void CTerrainEOS_CheckUnits()
{
}

void CTerrainPatch::RemUnit(CUnit *unit)
{
    s32 count = viewers.getLength();
    for (s32 i = 0; i < count; i++)
        if (viewers[i] == unit) {
            viewers.RemoveAt(i);
            break;
        }
}

void Terrain::Update(s32 ms)
{
    s32 step = ms / 4;
    // swapping these two lines (i first or count first) decides one comparison; which one matches changes with the headers
    s32 i = 0, count = fading.getLength();
    for (; i < count; i++) {
        s32 at = fading[i];
        u8 target = fog_fade[at] & 0xfe;
        s16 alpha = fog_colours[at * 4 + 3];
        if (target > alpha) {
            alpha += step;
            if (target <= alpha) {
                alpha = target;
                fog_fade[at] = 0;
                fading.RemoveAt(i);
                i--;
                count--;
            }
        } else {
            alpha -= step;
            if (alpha < 0) {
                alpha = 0;
                fog_fade[at] = 0;
                fading.RemoveAt(i);
                i--;
                count--;
            }
        }
        fog_colours[at * 4 + 3] = alpha;
    }
    for (s32 i = 0; i < patch_count; i++)
        patches[i].Update(ms);
}

void CTerrainPatch::AddBridge(CEntity *bridge)
{
    s32 count = decks.getLength();
    for (s32 i = 0; i < count; i++)
        if (decks[i] == bridge)
            return;
    decks.Push((CBridge *)bridge);
}

void Terrain::FreeCreep()
{
    if (zone_refs[0])
        delete[] zone_refs[0];
    zone_refs[0] = 0;
    if (zone_refs[1])
        delete[] zone_refs[1];
    zone_refs[1] = 0;
}

void Terrain::FillMappingCoordinatesForSecondTexture(CTerrainPatch *patch)
{
    if (patch->fine_uvs)
        delete[] patch->fine_uvs;
    patch->fine_uvs = 0;
    patch->fine_uvs = new fixed[800];
    for (s32 tz = 0; tz < 4; tz++)
        for (s32 tx = 0; tx < 4; tx++) {
            s32 across = 4 * unit;
            for (s32 i = 0; i < 5; i++)
                for (s32 j = 0; 5 > j; j++) {
                    u32 v = (tz * 4 + tx) * 25 + j * 5 + i;
                    patch->fine_uvs[2 * v] = FixMul(FixDiv(IntToFix(j), IntToFix(across)), IntToFix(1));
                    patch->fine_uvs[2 * v + 1] = IntToFix(1) - FixMul(FixDiv(IntToFix(i), IntToFix(across)), IntToFix(1));
                }
        }
}

void Terrain::RemoveBuildingBlueprintOnConstructionMap()
{
    if (!place_shown)
        return;
    place_shown = false;
    const PAABB3 *box = Level_GetBuildingBoundingBox(place_type);
    s32 x0 = FixToInt(place.x + box->min.x) - 2;
    s32 x1 = FixToInt(place.x + box->max.x) + 2;
    s32 z0 = FixToInt(place.z + box->min.z) - 2;
    s32 z1 = FixToInt(place.z + box->max.z) + 2;
    if (x0 < 0)
        x0 = 0;
    if (z0 < 0)
        z0 = 0;
    if (x1 >= cells_x)
        x1 = cells_x - 1;
    if (z1 >= cells_z)
        z1 = cells_z - 1;
    for (s32 x = x0; x <= x1; x++)
        for (s32 z = z0; z <= z1; z++)
            UpdateColorBuffers(IntToFix(x), IntToFix(z));
}

void Terrain::AllocateCreep()
{
    zone_refs[0] = new u16[width * cells_z];
    PMemSet(zone_refs[0], 0, cells_z * width * 2);
    zone_refs[1] = new u16[width * cells_z];
    PMemSet(zone_refs[1], 0, cells_z * width * 2);
}

void Terrain::LoadCollisionMapFromTga(const char *path)
{
    u8 *pixels = 0;
    u8 *palette = 0;
    s32 h = 0, w = 0, bpp = 0;
    Utils_TgaLoader(path, &pixels, &w, &h, &bpp, &palette);
    cells_z = h;
    cells_x = w;
    u32 size = cells_z * cells_x;
    if (grid[0])
        delete[] grid[0];
    grid[0] = 0;
    grid[0] = new u8[size];
    PMemSet(grid[0], 0, size);
    if (grid[1])
        delete[] grid[1];
    grid[1] = 0;
    grid[1] = new u8[size];
    PMemSet(grid[1], 0, size);
    for (u32 z = 0; z < cells_z; z++)
        for (u32 x = 0; x < cells_x; x++) {
            u8 *live = &grid[0][cells_x * (cells_z - z - 1) + x];
            u8 at = pixels[cells_x * z + x];
            *live = CTerrainEOS_GetIndexInCollisionColors(this, palette[at * 3] + (palette[at * 3 + 1] << 8) + (palette[at * 3 + 2] << 16));
            grid[1][x + cells_x * (cells_z - z - 1)] = 11;
        }
    width = cells_x;
    cells_x--;
    cells_z--;
    if (pixels)
        delete[] pixels;
    pixels = 0;
    if (palette)
        delete[] palette;
    palette = 0;
    if (grid_loaded)
        delete[] grid_loaded;
    grid_loaded = 0;
    grid_loaded = new u8[size];
    PMemCopy(grid_loaded, grid[0], size);
}

void Terrain::LoadHeightmapFromImage(const char *path)
{
    if (height_pixels)
        delete[] height_pixels;
    height_pixels = 0;
    height_flipped = true;
    u8 *palette = 0;
    Utils_TgaLoader(path, &height_pixels, &height_width, &height_height, &height_bpp, 0);
    CSceneManager::GetInstance()->camera->clamp_height = FixDiv(IntToFix(height_pixels[3]), IntToFix(10));
}

static const char *g_BuildGridPath = "terrain/creepGrid.png";

void Terrain::LoadTextures()
{
    build_grid_texture = CSceneManager::GetInstance()->textures->AddTexture(g_BuildGridPath, 0x8480, 0);
}

void Terrain::InitializeTerrain(const char *height, const char *collision)
{
    LoadCollisionMapFromTga(collision);
    CTerrainEOS_SetCollisionBoundaries(this);
    FreeCreep();
    AllocateCreep();
    LoadHeightmapFromImage(height);
    LoadTextures();
}

bool cBuildingShadow::IsInFOW()
{
    const PAABB3 *box = CMeshKeyFrameAnimation_GetCollisionBox(model);
    if (!CSceneManager::GetInstance()->world->terrain->IsInFOW(position.x + box->min.x, position.z + box->min.z))
        return false;
    if (!CSceneManager::GetInstance()->world->terrain->IsInFOW(position.x + box->max.x, position.z + box->min.z))
        return false;
    if (!CSceneManager::GetInstance()->world->terrain->IsInFOW(position.x + box->max.x, position.z + box->max.z))
        return false;
    if (!CSceneManager::GetInstance()->world->terrain->IsInFOW(position.x + box->min.x, position.z + box->max.z))
        return false;
    return true;
}

// draws the fog sheet, quartering it while it is partly out of view
s32 Terrain::RenderFOWRec(CCamera *camera, GLES *gl, PAABB3 box, s32 nx, s32 nz, s32 count, s32 first)
{
    if (!camera->TestAabb(box))
        return 0;
    if ((nz < 8 && nx < 8) || nz % 2 > 0 || nx % 2 > 0) {
        gl->glDrawElements(4, count, 0x1403, fog_indices + first);
        return count / 3;
    }
    nz /= 2;
    nx /= 2;
    count /= 4;
    PAABB3 piece = box;
    PVector3 &lo = piece.min, &hi = piece.max;
    PVector3 half = (box.max - box.min) / IntToFix(2);
    const PVector3 &h = half;
    hi.x -= h.x;
    hi.z -= h.z;
    s32 a = RenderFOWRec(camera, gl, piece, nx, nz, count, first);
    lo.z += h.z;
    hi.z += h.z;
    s32 b = RenderFOWRec(camera, gl, piece, nx, nz, count, first + nx * nz * 6);
    lo.z = box.min.z;
    hi.z = box.min.z + h.z;
    lo.x += h.x;
    hi.x += h.x;
    s32 c = RenderFOWRec(camera, gl, piece, nx, nz, count, first + nx * nz * 12);
    lo.z += h.z;
    hi.z += h.z;
    s32 d = RenderFOWRec(camera, gl, piece, nx, nz, count, first + nx * nz * 18);
    return a + b + c + d;
}

cBuildingShadow::~cBuildingShadow()
{
    if (model) {
        delete model;
        model = 0;
    }
}

s32 CTerrainPatch::RenderRet(GLES *gl, s32 *triangles)
{
    *triangles = 0;
    Terrain *terrain = CSceneManager::GetInstance()->world->terrain;
    if (!CSceneManager::GetInstance()->camera->TestAabb(box))
        return 0;
    g_SceneDrawCount++;
    gl->glVertexPointer(3, 0x1406, 0, vertices);
    if (terrain->show_footprints) {
        gl->glClientActiveTexture(0x84c1);
        gl->glTexCoordPointer(2, 0x140c, 0, fine_uvs);
    }
    gl->glClientActiveTexture(0x84c0);
    gl->glTexCoordPointer(2, 0x140c, 0, uvs);
    switch (g_DbgTerrainShadeMode) {
    case 0:
        gl->glColorPointer(4, 0x1401, 0, lit);
        gl->glDrawElements(4, flat_index_count, 0x1403, flat_indices);
        *triangles += flat_index_count / 3;
        break;
    case 1:
        gl->glColorPointer(4, 0x1401, 0, shown);
        gl->glDrawElements(4, index_count, 0x1403, indices);
        *triangles += index_count / 3;
        break;
    case 2:
        gl->glColorPointer(4, 0x1401, 0, layer_colours[0]);
        gl->glDrawElements(4, index_count, 0x1403, indices);
        *triangles += index_count / 3;
        break;
    case 3:
        gl->glColorPointer(4, 0x1401, 0, layer_colours[1]);
        gl->glDrawElements(4, index_count, 0x1403, indices);
        *triangles += index_count / 3;
        break;
    }
    return 1;
}

void cBuildingShadow::SetAnim(s32 mesh)
{
    if (mesh == -1)
        return;
    Instance_SetMesh(model, mesh, -1, -1);
}

s32 cBuildingShadow::Render(GLES *gl)
{
    gl->glPushMatrix();
    gl->glTranslatex(position.x, position.y, position.z);
    matrix.MultiplyGL(gl);
    s32 count = CMeshKeyFrameAnimation_Render(model, gl);
    gl->glPopMatrix();
    return count;
}

cBuildingShadow::cBuildingShadow()
{
    model = new CMeshKeyFrameAnimation;
}

s32 Terrain::RenderFOW(GLES *gl)
{
    gl->glFrontFace(0x901);
    gl->glShadeModel(0x1d01);
    gl->glEnableClientState(0x8074);
    gl->glEnableClientState(0x8076);
    gl->glDisableClientState(0x8078);
    gl->glDisable(0xde1);
    gl->glEnable(0xbe2);
    gl->glBlendFunc(0x302, 0x303);
    gl->glTexEnvx(0x2300, 0x2200, 0xbe2);
    gl->glDisable(0xb71);
    gl->glEnable(0xb44);
    gl->glColor4x(0, 0, 0, IntToFix(1));
    gl->glDisable(0xbc0);
    gl->glCullFace(0x404);
    gl->glVertexPointer(3, 0x140c, 0, fog_points);
    gl->glColorPointer(4, 0x1401, 0, fog_colours);
    s32 count = RenderFOWRec(CSceneManager::GetInstance()->camera, gl, fog_box, fog_nx - 1, fog_nz - 1,
                              fog_index_count, 0);
    gl->glFrontFace(0x900);
    gl->glCullFace(0x405);
    return count;
}

void CTerrainEOS_PutBuildingBlueprintOnConstructionMap(Terrain *terrain, const PVector3 *at, s32 type)
{
    s32 x;
    terrain->place_shown = true;
    terrain->place.x = IntToFix(FixToInt(at->x));
    terrain->place.y = IntToFix(FixToInt(at->y));
    terrain->place.z = IntToFix(FixToInt(at->z));
    PVector3 cell = ZERO;
    terrain->place_type = type;
    const PAABB3 *box = Level_GetBuildingBoundingBox(type);
    s32 x0 = FixToInt(terrain->place.x + box->min.x) - 2;
    s32 x1 = FixToInt(terrain->place.x + box->max.x) + 2;
    s32 z0 = FixToInt(terrain->place.z + box->min.z) - 2;
    s32 z1 = FixToInt(terrain->place.z + box->max.z) + 2;
    if (x0 < 0)
        x0 = 0;
    if (z0 < 0)
        z0 = 0;
    if (x1 >= terrain->cells_x)
        x1 = terrain->cells_x - 1;
    if (z1 >= terrain->cells_z)
        z1 = terrain->cells_z - 1;
    terrain->place_ok = true;
    for (x = x0; x <= x1; x++)
        for (s32 z = z0; z <= z1; z++) {
            cell.x = IntToFix(x);
            cell.y = 0;
            cell.z = IntToFix(z);
            if (CTerrainEOS_IsFreeForBuildingForPlayer(terrain, terrain->place_type, x, z)) {
                terrain->PutColorInConstructionColorBuffer(&cell, 0xff00ff00);
            } else {
                terrain->PutColorInConstructionColorBuffer(&cell, 0xff0000ff);
                terrain->place_ok = false;
            }
        }
}

// the height of the ground, or of the bridge there for something on layer 1
static inline fixed PlaneHeight(const PPlane3 &plane, const PVector3 &at)
{
    if (plane.normal.y == 0)
        return 0;
    s64 x = plane.normal.x;
    x *= at.x;
    return -FixDiv((fixed)(x >> 16) + FixMul(plane.normal.z, at.z) + plane.d, plane.normal.y);
}

fixed CTerrainEOS_GetHeight(Terrain *terrain, const PVector3 *position, s32 layer)
{
    if (position->x >= 0 && position->z >= 0) {
        s32 px = FixToInt(FixDiv(position->x, terrain->patch_size));
        if (px < terrain->patches_x) {
            s32 pz = FixToInt(FixDiv(position->z, terrain->patch_size));
            if (pz < terrain->patches_z) {
                CTerrainPatch *patch = &terrain->patches[terrain->patches_z * px + pz];
                s32 bridges = patch->decks.getLength();
                if (bridges > 0 && layer == 1) {
                    PickHit hit;
                    PVector3 from = *position;
                    from.y += IntToFix(100);
                    PVector3 step = -AXIS_Y * IntToFix(200);
                    for (s32 i = 0; i < bridges; i++)
                        if (((CEntity *)patch->decks[i])->RayHit(from, step, IntToFix(200), 2, &hit))
                            return hit.at.y;
                }
                s32 cx = FixToInt(FixDiv(position->x - patch->origin.x, terrain->cell_size));
                s32 cz = FixToInt(FixDiv(position->z - patch->origin.z, terrain->cell_size));
                s32 v = (cx & 3) * 5 + (cz & 3) + (terrain->per_patch * (cz >> 2) + (cx >> 2)) * 25;
                u32 v1 = v + 5, v2 = v + 1;
                PVector3 a, b, c;
                a.x = FIXED(patch->vertices[v].x);
                a.y = FIXED(patch->vertices[v].y);
                a.z = FIXED(patch->vertices[v].z);
                b.x = FIXED(patch->vertices[v1].x);
                b.y = FIXED(patch->vertices[v1].y);
                b.z = FIXED(patch->vertices[v1].z);
                c.x = FIXED(patch->vertices[v2].x);
                c.y = FIXED(patch->vertices[v2].y);
                c.z = FIXED(patch->vertices[v2].z);
                PPlane3 plane;
                plane.Create(a, b, c);
                return PlaneHeight(plane, *position);
            }
        }
    }
    return 0;
}

void Terrain_UnmarkBridge(Terrain *terrain, CBridge *bridge)
{
    if (!bridge->body)
        return;
    const PAABB3 *box = CMeshKeyFrameAnimation_GetCollisionBox(bridge->body);
    PVector3 at = bridge->position;
    if (!box)
        return;
    PVector3 corners[4];
    corners[0].x = (box->min.x * 80 + box->max.x * 20) / 100;
    corners[0].y = 0;
    corners[0].z = box->min.z;
    corners[1].x = (box->min.x * 80 + box->max.x * 20) / 100;
    corners[1].y = 0;
    corners[1].z = box->max.z;
    corners[2].x = (box->min.x * 20 + box->max.x * 80) / 100;
    corners[2].y = 0;
    corners[2].z = box->max.z;
    corners[3].x = (box->min.x * 20 + box->max.x * 80) / 100;
    corners[3].y = 0;
    corners[3].z = box->min.z;
    for (s32 i = 0; i < 4; i++) {
        corners[i].RotateY(bridge->prop_angle);
        corners[i].x += at.x;
        corners[i].y += at.y;
        corners[i].z += at.z;
        corners[i].x = FixToInt(corners[i].x);
        corners[i].y = FixToInt(corners[i].y);
        corners[i].z = FixToInt(corners[i].z);
    }
    CTerrainEOS_ColorateCollisionMap(terrain, terrain->grid[1], corners, 11, true);
    CTerrainEOS_DrawCollisionLine(terrain, terrain->grid[1], corners[1].x, corners[1].z, corners[2].x, corners[2].z, 11, true);
    CTerrainEOS_DrawCollisionLine(terrain, terrain->grid[1], corners[3].x, corners[3].z, corners[0].x, corners[0].z, 11, true);
}

void Terrain::Cleanup()
{
    for (s32 i = 0; i < patch_count; i++)
        patches[i].decks.Clear();
    s32 count = fog_nz * fog_nx;
    PMemSet(fog_viewers, 0, count);
    PMemSet(fog_fade, 0, count);
    fading.Clear();
    for (s32 i = 0; i < count; i++) {
        fog_colours[i * 4] = 0;
        fog_colours[i * 4 + 1] = 0;
        fog_colours[i * 4 + 2] = 0;
        fog_colours[i * 4 + 3] = ALPHA_FOGGED;
    }
}

void CTerrainPatch::AddShadow(s32 mesh, const PVector3 *position, const PMatrix3D &matrix)
{
    cBuildingShadow *ghost = new cBuildingShadow;
    ghosts.Push(ghost);
    ghost->position = *position;
    ghost->matrix = matrix;
    ghost->SetAnim(mesh);
}

Terrain::~Terrain()
{
    if (visible)
        delete[] visible;
    visible = 0;
    if (patches)
        delete[] patches;
    patches = 0;
    if (height_pixels)
        delete[] height_pixels;
    height_pixels = 0;
    if (grid_loaded)
        delete[] grid_loaded;
    grid_loaded = 0;
    if (grid[0])
        delete[] grid[0];
    grid[0] = 0;
    if (grid[1])
        delete[] grid[1];
    grid[1] = 0;
    if (fog_points)
        delete[] fog_points;
    fog_points = 0;
    if (fog_colours)
        delete[] fog_colours;
    fog_colours = 0;
    if (fog_indices)
        delete[] fog_indices;
    fog_indices = 0;
    if (fog_indices_coarse)
        delete[] fog_indices_coarse;
    fog_indices_coarse = 0;
    if (fog_viewers)
        delete[] fog_viewers;
    fog_viewers = 0;
    if (fog_fade)
        delete[] fog_fade;
    fog_fade = 0;
    if (zone_refs[0])
        delete[] zone_refs[0];
    zone_refs[0] = 0;
    if (zone_refs[1])
        delete[] zone_refs[1];
    zone_refs[1] = 0;
    CSceneManager::GetInstance()->textures->FreeTexture(build_grid_texture);
}

Terrain::Terrain()
    : patches(0), visible(0), patch_count(0), visible_count(0), patches_x(0), patches_z(0), tiles_x(0), tiles_z(0),
      unit(0), cell_size(0), patch_units(0), patch_size(0), height_flipped(false), height_pixels(0),
      show_footprints(false), cells_x(0), cells_z(0), width(0), grid_loaded(0), play_x0(0), play_z0(0), play_x1(0),
      play_z1(0), height_bpp(1),
      place_type(-1), place_shown(false), place_ok(false), fog_points(0),
      fog_colours(0), fog_indices(0), fog_indices_coarse(0), fog_viewers(0), fog_fade(0), fading(16, 16)
{
    place.x = 0;
    place.y = 0;
    place.z = 0;
    g_DrawListCount = 0;
    zone_refs[0] = 0;
    zone_refs[1] = 0;
    PMemSet(grid, 0, sizeof grid);
    PMemSet(&build_grid_texture, 0, sizeof build_grid_texture);
}

CTerrainPatch::~CTerrainPatch()
{
    entities.Clear();
    bridges.Clear();
    s32 count = ghosts.getLength();
    for (s32 i = 0; i < count; i++)
        if (ghosts[i]) {
            delete ghosts[i];
            ghosts[i] = 0;
        }
    if (vertices)
        delete[] vertices;
    vertices = 0;
    if (uvs)
        delete[] uvs;
    uvs = 0;
    if (fine_uvs)
        delete[] fine_uvs;
    fine_uvs = 0;
    if (lit)
        delete[] lit;
    lit = 0;
    if (shown)
        delete[] shown;
    shown = 0;
    if (layer_colours[0])
        delete[] layer_colours[0];
    layer_colours[0] = 0;
    if (layer_colours[1])
        delete[] layer_colours[1];
    layer_colours[1] = 0;
    if (indices)
        delete[] indices;
    indices = 0;
    if (flat_indices)
        delete[] flat_indices;
    flat_indices = 0;
}

CTerrainPatch::CTerrainPatch()
    : vertices(0), uvs(0), fine_uvs(0), lit(0), shown(0), indices(0), flat_indices(0), index_count(0), flat_index_count(0),
      decks(1, 1), ghosts(1, 3), viewers(5, 5), chunk(0), index_x(0), index_z(0)
{
    PMemSet(layer_colours, 0, sizeof layer_colours);
    box.Zero();
}

void Terrain_MarkBridge(Terrain *terrain, CBridge *bridge)
{
    if (!bridge->body)
        return;
    const PAABB3 *box = CMeshKeyFrameAnimation_GetCollisionBox(bridge->body);
    PVector3 at = bridge->position;
    if (!box)
        return;
    PVector3 corners[4];
    corners[0].x = (box->min.x * 80 + box->max.x * 20) / 100;
    corners[0].y = 0;
    corners[0].z = box->min.z;
    corners[1].x = (box->min.x * 80 + box->max.x * 20) / 100;
    corners[1].y = 0;
    corners[1].z = box->max.z;
    corners[2].x = (box->min.x * 20 + box->max.x * 80) / 100;
    corners[2].y = 0;
    corners[2].z = box->max.z;
    corners[3].x = (box->min.x * 20 + box->max.x * 80) / 100;
    corners[3].y = 0;
    corners[3].z = box->min.z;
    for (s32 i = 0; i < 4; i++) {
        corners[i].RotateY(bridge->prop_angle);
        corners[i].x += at.x;
        corners[i].y += at.y;
        corners[i].z += at.z;
        corners[i].x = FixToInt(corners[i].x);
        corners[i].y = FixToInt(corners[i].y);
        corners[i].z = FixToInt(corners[i].z);
    }
    CTerrainEOS_ColorateCollisionMap(terrain, terrain->grid[1], corners, 0, true);
    CTerrainEOS_DrawCollisionLine(terrain, terrain->grid[1], corners[1].x, corners[1].z, corners[2].x, corners[2].z, 4, true);
    CTerrainEOS_DrawCollisionLine(terrain, terrain->grid[1], corners[3].x, corners[3].z, corners[0].x, corners[0].z, 4, true);
}

void Terrain_UnmarkBuildingFootprint(Terrain *terrain, CEntity *entity)
{
    CBuilding *building = (CBuilding *)entity;
    if (building->body)
        CMeshKeyFrameAnimation_GetCollisionBox(building->body);
    for (s32 x = building->cell_x0; x <= building->cell_x1; x++)
        for (s32 z = building->cell_z0; z <= building->cell_z1; z++) {
            s32 cell = terrain->width * z + x;
            if (terrain->grid[0][cell] == 12) {
                u8 *live = &terrain->grid[0][cell];
                s32 value = terrain->grid_loaded[cell];
                for (s32 zone = 1; zone >= 0; zone--)
                    if (terrain->zone_refs[zone][cell]) {
                        value = g_ZoneCell[zone];
                        break;
                    }
                *live = value;
                terrain->UpdateColorBuffers(IntToFix(x), IntToFix(z));
            }
        }
    if (building->kind == 6) {
        if (building->GetAllegiance() == 0) {
            s32 reach = GetBuildingStat(building->GetFaction(), building->GetSubType(), 9);
            CTerrainEOS_EraseCreepZone(terrain, building->cell_x0, building->cell_x1, building->cell_z0, building->cell_z1, reach);
        }
    } else if (building->kind == 11) {
        if (building->GetAllegiance() == 0 && ((CGarrison *)entity)->placed_by_vehicle) {
            s32 reach = GetBuildingStat(building->GetFaction(), building->GetSubType(), 9);
            CTerrainEOS_EraseCreepZone(terrain, building->cell_x0, building->cell_x1, building->cell_z0, building->cell_z1, reach);
        }
    }
}

void Terrain_MarkBuildingFootprint(Terrain *terrain, CEntity *entity)
{
    CBuilding *building = (CBuilding *)entity;
    const PAABB3 *box = 0;
    if (building->body)
        box = CMeshKeyFrameAnimation_GetCollisionBox(building->body);
    PVector3 at = building->position;
    building->cell_x0 = FixToInt(at.x + box->min.x);
    building->cell_z0 = FixToInt(at.z + box->min.z);
    building->cell_x1 = FixToInt(at.x + box->max.x);
    building->cell_z1 = FixToInt(at.z + box->max.z);
    if (building->cell_x0 < 0)
        building->cell_x0 = 0;
    if (building->cell_z0 < 0)
        building->cell_z0 = 0;
    if (building->cell_x1 >= terrain->cells_x)
        building->cell_x1 = terrain->cells_x - 1;
    if (building->cell_z1 >= terrain->cells_z)
        building->cell_z1 = terrain->cells_z - 1;
    if (building->kind == 6) {
        if (building->GetAllegiance() == 0) {
            s32 reach = GetBuildingStat(building->GetFaction(), building->GetSubType(), 9);
            CTerrainEOS_ApplyCreepZone(terrain, building->cell_x0, building->cell_x1, building->cell_z0, building->cell_z1, reach);
        }
    } else if (building->kind == 11) {
        if (building->GetAllegiance() == 0 && ((CGarrison *)entity)->placed_by_vehicle) {
            s32 reach = GetBuildingStat(building->GetFaction(), building->GetSubType(), 9);
            CTerrainEOS_ApplyCreepZone(terrain, building->cell_x0, building->cell_x1, building->cell_z0, building->cell_z1, reach);
        }
    }
    for (s32 x = building->cell_x0; x <= building->cell_x1; x++)
        for (s32 z = building->cell_z0; z <= building->cell_z1; z++) {
            s32 cell = terrain->width * z + x;
            if (terrain->grid[0][cell] <= 10) {
                terrain->grid[0][cell] = 12;
                terrain->UpdateColorBuffers(IntToFix(x), IntToFix(z));
            }
        }
}

void CTerrainPatch::AddChild(CEntity *entity)
{
    if (!entity->IsEntity())
        return;
    const PAABB3 *bounds = 0;
    if (entity->body)
        bounds = CMeshKeyFrameAnimation_GetCollisionBox(entity->body);
    CList<CEntity *> *at;
    if (entity->kind == 8) {
        Terrain *terrain = CSceneManager::GetInstance()->world->terrain;
        const u8 *deck = ((CBridge *)entity)->deck;
        s32 cells_z = terrain->cells_z, stride = terrain->width, cells_x = terrain->cells_x;
        for (s32 z = 0; z < cells_z; z++) {
            for (s32 x = 0; x < cells_x; x++) {
                if (deck[stride * z + x] == 1)
                    terrain->GetPatch(x, z)->AddBridge(entity);
            }
        }
        AddBridge(entity);
        at = &bridges;
        while (at->next)
            at = at->next;
        at->next = new CList<CEntity *>;
        at->next->value = entity;
    } else {
        at = &entities;
        while (at->next)
            at = at->next;
        at->next = new CList<CEntity *>;
        at->next->value = entity;
    }
    if (bounds) {
        AddPoint(box, entity->position + bounds->min);
        AddPoint(box, entity->position + bounds->max);
    }
}

bool CTerrainPatch::RemoveSceneNode(CEntity *entity)
{
    s32 i = 0;
    CEntity *other;
    for (CListIterator<CEntity *> it(entities); it.Read(&other); it.Advance(), i++)
        if (other == entity) {
            entities.RemoveAt(i);
            return true;
        }
    s32 count = decks.getLength();
    for (s32 j = 0; j < count; j++)
        if (decks[j] == entity) {
            decks.RemoveAt(j);
            break;
        }
    i = 0;
    for (CListIterator<CEntity *> it(bridges); it.Read(&other); it.Advance(), i++)
        if ((CBridge *)other == (CBridge *)entity) {
            bridges.RemoveAt(i);
            return true;
        }
    return false;
}

void Terrain::RemoveSceneNode(CEntity *entity)
{
    for (s32 i = 0; i < patch_count; i++)
    {
        if (patches[i].RemoveSceneNode(entity))
            return;
    }
}

s32 CTerrainPatch::DrawEntities(GLES *gl)
{
    s32 n;
    s32 drawn = 0;
    CEntity *entity, *next;
    CListIterator<CEntity *> it(entities);
    for (; it.Read(&next); it.Advance()) {
        if (!next->IsEntity()) {
            drawn += ((CTerrainPatch *)it.Get())->Render(gl);    // vt+0x0c
        } else {
            entity = it.Get();
            CMeshKeyFrameAnimation *body = entity->body;
            n = g_DrawListCount;
            g_DrawList[n] = entity;
            g_DrawListKeys[n] = (body ? body->GetTexture() * 1000000 : 0) + entity->kind * 1000 + entity->type;
            g_DrawListCount = n + 1;
        }
    }
    if (g_SelectionManager->fog) {
        s32 i, count = ghosts.getLength();
        for (i = 0; i < count; i++)
            drawn += ghosts[i]->Render(gl);
    }
    return drawn;
}

s32 CTerrainPatch::RenderBridges(GLES *gl)
{
    s32 drawn = 0;
    CEntity *entity;
    for (CListIterator<CEntity *> it(bridges); it.Read(&entity); it.Advance())
        drawn += ((CTerrainPatch *)entity)->Render(gl);
    return drawn;
}

// the ground, then what stands on it: shadows, bridges, and the models sorted by what they are drawn with
s32 Terrain::Render(GLES *gl)
{
    CSceneManager *scene = CSceneManager::GetInstance();
    switch (g_DbgTerrainShadeMode) {
    case 0:
        gl->glShadeModel(0x1d01);
        break;
    case 1:
    case 2:
    case 3:
        gl->glShadeModel(0x1d00);
        break;
    }
    gl->glEnableClientState(0x8074);
    gl->glEnableClientState(0x8076);
    if (show_footprints) {
        gl->glClientActiveTexture(0x84c1);
        gl->glEnableClientState(0x8078);
    }
    gl->glClientActiveTexture(0x84c0);
    gl->glEnableClientState(0x8078);
    if (g_DbgTerrainTextureEnabled) {
        if (show_footprints) {
            gl->glActiveTexture(0x84c1);
            gl->glEnable(0xde1);
        }
        gl->glActiveTexture(0x84c0);
        gl->glEnable(0xde1);
    } else {
        if (show_footprints) {
            gl->glActiveTexture(0x84c1);
            gl->glDisable(0xde1);
        }
        gl->glActiveTexture(0x84c0);
        gl->glDisable(0xde1);
    }
    if (show_footprints) {
        gl->glActiveTexture(0x84c1);
        scene->textures->SetTexture(build_grid_texture);
    }
    gl->glActiveTexture(0x84c0);
    scene->textures->SetTexture(scene->world->texture);
    if (show_footprints) {
        gl->glDisable(0xbc0);
        gl->glEnable(0xbe2);
        gl->glBlendFunc(0x302, 0x303);
        gl->glTexEnvx(0x2300, 0x2200, 0x8570);
        gl->glTexEnvx(0x2300, 0x8571, 0x2100);
        gl->glTexEnvx(0x2300, 0x8580, 0x1702);
        gl->glTexEnvx(0x2300, 0x8581, 0x8578);
        gl->glTexEnvx(0x2300, 0x8590, 0x300);
        gl->glTexEnvx(0x2300, 0x8591, 0x300);
        gl->glTexEnvx(0x2300, 0x8572, 0x2100);
        gl->glTexEnvx(0x2300, 0x8588, 0x1702);
        gl->glTexEnvx(0x2300, 0x8589, 0x8578);
        gl->glTexEnvx(0x2300, 0x8598, 0x302);
        gl->glTexEnvx(0x2300, 0x8599, 0x302);
    } else {
        gl->glTexEnvx(0x2300, 0x2200, g_DbgTerrainModulate ? 0x2100 : 0x1e01);
    }
    CCamera *camera = CSceneManager::GetInstance()->camera;
    s32 drawn = 0;
    s32 triangles;
    if (camera->dirty) {
        camera->CalculateCameraProiectionOnTerrain();
        visible_count = 0;
        for (s32 i = 0; i < patch_count; i++)
            if (patches[i].RenderRet(gl, &triangles) == 1) {
                drawn += triangles;
                visible[visible_count] = &patches[i];
                visible_count++;
            }
        camera->dirty = false;
    } else {
        for (s32 i = 0; i < visible_count; i++) {
            visible[i]->RenderRet(gl, &triangles);
            drawn += triangles;
        }
    }
    RemoveBuildingBlueprintOnConstructionMap();
    gl->glDisableClientState(0x8074);
    gl->glDisableClientState(0x8076);
    gl->glTexEnvx(0x2300, 0x2200, 0x1e01);
    gl->glShadeModel(0x1d00);
    if (show_footprints) {
        gl->glClientActiveTexture(0x84c1);
        gl->glDisableClientState(0x8078);
        gl->glActiveTexture(0x84c1);
        gl->glDisable(0xde1);
    }
    gl->glClientActiveTexture(0x84c0);
    gl->glDisableClientState(0x8078);
    gl->glActiveTexture(0x84c0);
    gl->glDisable(0xde1);
    drawn += g_RedAlert3->AfterTerreinRender(1);
    for (s32 i = 0; i < visible_count; i++)
        drawn += visible[i]->RenderBridges(gl);
    drawn += g_RedAlert3->AfterTerreinRender(0);
    gl->glEnable(0xbc0);
    gl->glAlphaFuncx(0x204, 0);
    g_DrawListCount = 0;
    g_DrawListTexture = -1;
    for (s32 i = 0; i < visible_count; i++)
        drawn += visible[i]->DrawEntities(gl);
    for (s32 n = g_DrawListCount; n > 0; n--) {
        bool sorted = true;
        for (s32 i = 0; i < n - 1; i++)
            if (g_DrawListKeys[i] > g_DrawListKeys[i + 1]) {
                CEntity *entity = g_DrawList[i];
                g_DrawList[i] = g_DrawList[i + 1];
                g_DrawList[i + 1] = entity;
                s32 key = g_DrawListKeys[i];
                g_DrawListKeys[i] = g_DrawListKeys[i + 1];
                g_DrawListKeys[i + 1] = key;
                sorted = false;
            }
        if (sorted)
            break;
    }
    for (s32 i = 0; i < g_DrawListCount; i++)
        drawn += ((CTerrainPatch *)g_DrawList[i])->Render(gl);    // vt+0x0c
    return drawn + g_RedAlert3->BeforeEntsRender();
}

void CTerrainPatch::RefreshFOW()
{
    s32 i, n;
    n = viewers.getLength();
    for (i = 0; i < n; i++)
        ((CEntity *)viewers[i])->CheckFOW();
    CEntity *entity;
    CListIterator<CEntity *> it(entities);
    while (it.Take(&entity))
        entity->CheckFOW();
    n = ghosts.getLength();
    for (i = 0; i < n; i++)
        if (!ghosts[i]->IsInFOW()) {
            if (ghosts[i]) {
                delete ghosts[i];
                ghosts[i] = 0;
            }
            ghosts.RemoveAt(i);
            i--;
            n--;
        }
}

// a viewer leaves: points nobody else sees fade back to fog
void CTerrainEOS_ClearFOW(Terrain *terrain, fixed x, fixed z, fixed radius)
{
    s32 i, j, px, pz, x0, z0, x1, z1;
    fixed reach;
    reach = FixMul(radius, radius);
    x0 = FixToInt(FixDiv(x - radius, IntToFix(terrain->fog_spacing)));
    z0 = FixToInt(FixDiv(z - radius, IntToFix(terrain->fog_spacing)));
    x1 = FixToInt(FixDiv(x + radius, IntToFix(terrain->fog_spacing))) + 1;
    z1 = FixToInt(FixDiv(z + radius, IntToFix(terrain->fog_spacing))) + 1;
    s32 from_z = z0, to_z = z1;
    if (x0 < 0)
        x0 = 0;
    if (z0 < 0)
        z0 = 0;
    if (x1 >= terrain->fog_nx)
        x1 = terrain->fog_nx - 1;
    if (z1 >= terrain->fog_nz)
        z1 = terrain->fog_nz - 1;
    for (j = z0; j < z1; j++)
        for (i = x0; i < x1; i++) {
            s32 at = terrain->fog_nz * i + j;
            s64 dx = terrain->fog_points[at].x - x;
            s64 dz = terrain->fog_points[at].z - z;
            if (reach > FixMul(dz, dz) + FixMul(dx, dx)) {
                terrain->fog_viewers[at]--;
                if (terrain->fog_viewers[at] == 0) {
                if (!(terrain->fog_fade[at] & 1))
                    terrain->fading.Push(at);
                terrain->fog_fade[at] = ALPHA_FOGGED | 1;
                }
            }
        }
    s32 per = terrain->per_patch;
    s32 px0 = x0 / per - 2;
    s32 px1 = x1 / per + 2;
    s32 pz1 = to_z / per + 2;
    if (px0 < 0)
        px0 = 0;
    if (px1 >= terrain->patches_x)
        px1 = terrain->patches_x - 1;
    if (pz1 >= terrain->patches_z)
        pz1 = terrain->patches_z - 1;
    pz = from_z / per - 2;
    if (pz < 0)
        pz = 0;
    for (; pz < pz1; pz++)
        for (px = px0; px < px1; px++)
            terrain->patches[terrain->patches_z * px + pz].RefreshFOW();
}

void CTerrainEOS_SetFOW(Terrain *terrain, fixed x, fixed z, fixed radius)
{
    s32 i, j, px, pz, x0, z0, x1, z1;
    fixed reach;
    reach = FixMul(radius, radius);
    x0 = FixToInt(FixDiv(x - radius, IntToFix(terrain->fog_spacing)));
    z0 = FixToInt(FixDiv(z - radius, IntToFix(terrain->fog_spacing)));
    x1 = FixToInt(FixDiv(x + radius, IntToFix(terrain->fog_spacing))) + 1;
    z1 = FixToInt(FixDiv(z + radius, IntToFix(terrain->fog_spacing))) + 1;
    s32 from_z = z0, to_z = z1;
    if (x0 < 0)
        x0 = 0;
    if (z0 < 0)
        z0 = 0;
    if (x1 >= terrain->fog_nx)
        x1 = terrain->fog_nx - 1;
    if (z1 >= terrain->fog_nz)
        z1 = terrain->fog_nz - 1;
    for (j = z0; j < z1; j++)
        for (i = x0; i < x1; i++) {
            s32 at = terrain->fog_nz * i + j;
            s64 dx = terrain->fog_points[at].x - x;
            s64 dz = terrain->fog_points[at].z - z;
            if (reach > FixMul(dz, dz) + FixMul(dx, dx)) {
                if (!(terrain->fog_fade[at] & 1)) {
                    terrain->fading.Push(at);
                    if (terrain->fog_colours[at * 4 + 3] == ALPHA_FOGGED)
                        terrain->fog_colours[at * 4 + 3] = ALPHA_FOGGED - 1;
                }
                terrain->fog_fade[at] = 1;
                terrain->fog_viewers[at]++;
            }
        }
    s32 per = terrain->per_patch;
    s32 px0 = x0 / per - 2;
    s32 px1 = x1 / per + 2;
    s32 pz1 = to_z / per + 2;
    if (px0 < 0)
        px0 = 0;
    if (px1 >= terrain->patches_x)
        px1 = terrain->patches_x - 1;
    if (pz1 >= terrain->patches_z)
        pz1 = terrain->patches_z - 1;
    pz = from_z / per - 2;
    if (pz < 0)
        pz = 0;
    for (; pz < pz1; pz++)
        for (px = px0; px < px1; px++)
            terrain->patches[terrain->patches_z * px + pz].RefreshFOW();
}

PVector3 CTerrainEOS_GetFaceNormal(Terrain *terrain, const PVector3 *position)
{
    if (position->x < 0 || position->z < 0)
        return AXIS_Y;
    s32 px = FixToInt(FixDiv(position->x, terrain->patch_size)), pz;
    if (px >= terrain->patches_x)
        goto outside;
    pz = FixToInt(FixDiv(position->z, terrain->patch_size));
    if (pz >= terrain->patches_z) {
outside:
        return AXIS_Y;
    }
    CTerrainPatch *patch = &terrain->patches[terrain->patches_z * px + pz];
    fixed fx = FixDiv(position->x - patch->origin.x, terrain->cell_size);
    fixed fz = FixDiv(position->z - patch->origin.z, terrain->cell_size);
    s32 cx = FixToInt(fx), cz = FixToInt(fz);
    s32 quad = (terrain->per_patch * (cz >> 2) + (cx >> 2)) * 32;
    quad += ((cz & 3) * 4 + (cx & 3)) * 2;
    if (fx > terrain->cell_size - fz)
        quad++;
    quad *= 3;
    PFloat3 a = patch->vertices[(s16)patch->indices[quad++]];
    PFloat3 b = patch->vertices[(s16)patch->indices[quad++]];
    PFloat3 c = patch->vertices[(s16)patch->indices[quad]];
    PFloat3 ab, ac;
    ab = SubFloat(b, a);
    ac = SubFloat(c, a);
    PFloat3 n = CrossProductFloat(ab, ac);
    PVector3 normal;
    normal.x = FIXED(n.x);
    normal.y = FIXED(n.y);
    normal.z = FIXED(n.z);
    normal.Normalize2();
    return normal;
}

// The names of these four are guesses. That they were functions, and what they take, shows in the order of the stack slots of
// CTerrainEOS_GeneratePatch
static inline float Away(const float &a) { return __builtin_fabsf(a); }
static inline s32 Away(s32 a) { return __builtin_abs(a); }
static inline PVector3 ToFixed3(float x, float y, float z) { return PVector3(FIXED(x), FIXED(y), FIXED(z)); }

// a tile's own turn and mirror with the map's put on top
static inline u8 Turned(u8 way, u8 by)
{
    if (way & 4) {
        if (by & 1)
            way ^= 2;
        if (by & 2)
            way ^= 1;
        if (by & 4)
            way ^= 7;
        return way;
    }
    return way ^ by;
}

#define MM(d, a, b) float m##d = (p##a.y + p##b.y) * 0.5f
// in two steps at the edges and in one in the middle only because the slots come out in the original's order this way: a stand-in
#define BEND(d, a, mid, b) float d = p##mid.y - m##d; d = Away(d)
#define MIDDLE_BEND(d, a, mid, b) float d = Away(p##mid.y - m##d)
// one byte of each sum: large differences can wrap round and pass for small
#define ADD_BEND(sum, a, mid, b) sum += Away((c##a[k] + c##b[k]) / 2 - c##mid[k])
#define EDGE_BENDS MM(d0, 0, 2); MM(d1, 0, 6); MM(d2, 2, 8); MM(d3, 6, 8); BEND(d1, 0, 3, 6); BEND(d0, 0, 1, 2); BEND(d2, 2, 5, 8); BEND(d3, 6, 7, 8);
#define MIDDLE_BENDS MM(d4, 1, 7); MM(d5, 3, 5); MIDDLE_BEND(d4, 1, 4, 7); MIDDLE_BEND(d5, 3, 4, 5);
#define FLAT(d) d < 0.009f
#define EDGES_FLAT FLAT(d0) && FLAT(d1) && FLAT(d2) && FLAT(d3)
#define MIDDLE_FLAT FLAT(d4) && FLAT(d5)

// The mesh of one patch. A grid point's height is the height picture's alpha / 10 and its colour, the light baked
// into the map, the same pixel's red, green and blue. Each tile has 5 by 5 points, x running slowest.
void CTerrainEOS_GeneratePatch(Terrain *terrain, CTerrainPatch *patch, s32 index_x, s32 index_z, const PAtlasTile *atlas,
                         const s16 *map, const u8 *turns, s32 per, s32 n, s32 atlas_size)
{
    PFloat3 p0, p1, p2, p3, p4, p5, p6, p7, p8;
    s32 tx, tz, j, i, base, flat;
    const PAtlasTile *tile;
    u8 turned;
    fixed u, v, w, h;
    const u8 *c0, *c1, *c2, *c3, *c4, *c5, *c6, *c7, *c8;
    u8 b0, b1, b2, b3, b5, b4;
    s32 first_i, first_j, second_i, second_j, squares, k;
    patch->index_x = index_x;
    patch->index_z = index_z;
    index_x *= per;
    index_z *= per;

    const s32 points = (n + 1) * (n + 1) * per * per;
    s32 count = n * n * 6 * per * per;
    patch->index_count = count;
    patch->vertices = new PFloat3[points];
    patch->uvs = new fixed[points * 2];
    patch->indices = new u16[count];
    patch->flat_indices = new u16[count];
    u32 *lit = new u32[points];
    patch->lit = lit;
    PMemSet(lit, 0, points * 4);
    patch->shown = new u32[points];
    PMemSet(patch->shown, 0, points * 4);
    patch->layer_colours[0] = new u32[points];
    PMemSet(patch->layer_colours[0], 0, points * 4);
    patch->layer_colours[1] = new u32[points];
    PMemSet(patch->layer_colours[1], 0, points * 4);
    flat = 0;
    for (tz = index_z; tz < index_z + per; tz++)
        for (tx = index_x; tx < index_x + per; tx++) {
            tile = &atlas[map[terrain->tiles_x * tz + tx]];
            turned = turns[terrain->tiles_x * tz + tx];
            u = IntToFix(tile->u) / atlas_size;
            v = IntToFix(tile->v) / atlas_size;
            w = IntToFix(tile->w) / atlas_size;
            h = IntToFix(tile->h) / atlas_size;
            s32 size = terrain->unit * n;
#define ordinal ((tz - index_z) * per + tx - index_x)
            base = (n + 1) * (n + 1) * ordinal;
            for (i = 0; i < (n + 1); i++)        // along z
                for (j = 0; j < (n + 1); j++) {  // along x
                    s32 point = (n + 1) * j + i + base;
                    s32 height;
                    if (terrain->height_flipped) {
                        s32 pixel = terrain->height_bpp
                                    * (terrain->height_width * (terrain->height_height - 1 - (n * tz + i)) + n * tx + j);
                        height = terrain->height_pixels[pixel + terrain->height_bpp - 1];
                        ((u8 *)patch->lit)[(point << 2)] = terrain->height_pixels[pixel + 2];
                        ((u8 *)patch->lit)[(point << 2) + 1] = terrain->height_pixels[pixel + 1];
                        ((u8 *)patch->lit)[(point << 2) + 2] = terrain->height_pixels[pixel];
                        ((u8 *)patch->lit)[(point << 2) + 3] = 255;
                    } else {
                        height = terrain->height_pixels[terrain->height_bpp
                                                        * (terrain->height_width * (n * tz + i) + n * tx + j)];
                        ((u8 *)patch->lit)[(point << 2)] = 255;
                        ((u8 *)patch->lit)[(point << 2) + 1] = 255;
                        ((u8 *)patch->lit)[(point << 2) + 2] = 255;
                        ((u8 *)patch->lit)[(point << 2) + 3] = 255;
                    }
                    patch->vertices[point].x = (float)(size * tx + terrain->unit * j);
                    patch->vertices[point].y = (float)height / 10.0f;
                    patch->vertices[point].z = (float)(size * tz + terrain->unit * i);
                    const PFloat3 &at = patch->vertices[point];
                    PVector3 corner;
                    corner = ToFixed3(at.x, at.y, at.z);
                    AddPoint(patch->box, corner);
                    u8 turn = Turned(tile->turn, turned);
                    if (turn & 4) {
                        patch->uvs[point + point] = u + FixMul(w, FixDiv(IntToFix(i), IntToFix(size)));
                        patch->uvs[point + point + 1] = IntToFix(1) - (v + h - FixMul(h, FixDiv(IntToFix(j), IntToFix(size))));
                    } else {
                        patch->uvs[point + point] = u + FixMul(w, FixDiv(IntToFix(j), IntToFix(size)));
                        patch->uvs[point + point + 1] = IntToFix(1) - v - FixMul(h, FixDiv(IntToFix(i), IntToFix(size)));
                    }
                    if (turn & 1)
                        patch->uvs[point + point] = (u << 1) + w - patch->uvs[point + point];
                    if (turn & 2)
                        patch->uvs[point + point + 1] = IntToFix(1) - (v + h + v - (IntToFix(1) - patch->uvs[point + point + 1]));
                    if (n * tz + i > 0)
                        terrain->FillColorBuffers(patch, (n * tz + i - 1) * terrain->width + n * tx + j, point);
                    else
                        terrain->FillColorBuffers(patch, (n * tz + i) * terrain->width + n * tx + j, point);
                }
            k = n * n * 6 * ordinal;
            for (i = 0; i < n; i++)
                for (j = 0; j < n; j++) {
                    s32 p = (n + 1) * j + i + base;
                    ((s16 *)patch->indices)[k++] = p;
                    ((s16 *)patch->indices)[k++] = p + n + 1;
                    ((s16 *)patch->indices)[k++] = p + 1;
                    ((s16 *)patch->indices)[k++] = p + n + 1;
                    ((s16 *)patch->indices)[k++] = p + n + 2;
                    ((s16 *)patch->indices)[k++] = p + 1;
                }
            // the list with flat ground joined up: 2 by 2 cells as one square, and a flat tile as one
            s32 start = flat;
            first_i = first_j = second_i = second_j = -1;
            squares = 0;
            for (i = 0; i < n; i++)
                for (j = 0; j < n; j++) {
                    if ((i == first_i && j == first_j) || (i == second_i && j == second_j)) {
                        j++;
                        continue;
                    }
                    s32 p = (n + 1) * j + i + base;
                    bool join = false;
                    if (!(i == first_i && first_j == j + 1) && !(i == second_i && second_j == j + 1) && i < n - 1
                        && j < n - 1) {
                        p0 = patch->vertices[p];
                        p1 = patch->vertices[p + 1];
                        p2 = patch->vertices[p + 2];
                        p3 = patch->vertices[p + n + 1];
                        p4 = patch->vertices[p + n + 2];
                        p5 = patch->vertices[p + n + 3];
                        p6 = patch->vertices[p + n + n + 2];
                        p7 = patch->vertices[p + n + n + 3];
                        p8 = patch->vertices[p + n + n + 4];
                        c0 = (const u8 *)patch->lit + (p << 2);
                        c1 = (const u8 *)patch->lit + ((p + 1) << 2);
                        c2 = (const u8 *)patch->lit + ((p + 2) << 2);
                        c3 = (const u8 *)patch->lit + ((p + n + 1) << 2);
                        c4 = (const u8 *)patch->lit + ((p + n + 2) << 2);
                        c5 = (const u8 *)patch->lit + ((p + n + 3) << 2);
                        c6 = (const u8 *)patch->lit + ((p + n + n + 2) << 2);
                        c7 = (const u8 *)patch->lit + ((p + n + n + 3) << 2);
                        c8 = (const u8 *)patch->lit + ((p + n + n + 4) << 2);
                        b0 = b1 = b2 = b3 = b4 = b5 = 0;
                        for (k = 0; k < 3; k++) {
                            ADD_BEND(b0, 0, 1, 2);
                            ADD_BEND(b1, 0, 3, 6);
                            ADD_BEND(b2, 6, 7, 8);
                            ADD_BEND(b3, 2, 5, 8);
                            ADD_BEND(b4, 3, 4, 5);
                            ADD_BEND(b5, 1, 4, 7);
                        }
                        EDGE_BENDS
                        if (EDGES_FLAT) {
                            MIDDLE_BENDS
                            if (MIDDLE_FLAT && b0 < 100 && b1 < 100 && b2 < 100 && b3 < 100 && b4 < 100 && b5 < 100) {
                                ((s16 *)patch->flat_indices)[flat++] = p;
                                ((s16 *)patch->flat_indices)[flat++] = p + n + 1 + n + 1;
                                ((s16 *)patch->flat_indices)[flat++] = p + 2;
                                ((s16 *)patch->flat_indices)[flat++] = p + n + 1 + n + 1;
                                ((s16 *)patch->flat_indices)[flat++] = p + n + 1 + n + 3;
                                ((s16 *)patch->flat_indices)[flat++] = p + 2;
                                if (first_j < second_j) {
                                    first_i = i + 1;
                                    first_j = j;
                                } else {
                                    second_i = i + 1;
                                    second_j = j;
                                }
                                squares++;
                                join = true;
                            }
                        }
                    }
                    if (join) {
                        j++;
                    } else {
                        ((s16 *)patch->flat_indices)[flat++] = p;
                        ((s16 *)patch->flat_indices)[flat++] = p + n + 1;
                        ((s16 *)patch->flat_indices)[flat++] = p + 1;
                        ((s16 *)patch->flat_indices)[flat++] = p + n + 1;
                        ((s16 *)patch->flat_indices)[flat++] = p + n + 2;
                        ((s16 *)patch->flat_indices)[flat++] = p + 1;
                    }
                }
            if (squares == 4) {
                p0 = patch->vertices[base];
                p1 = patch->vertices[base + 2];
                p2 = patch->vertices[base + 4];
                p3 = patch->vertices[base + n + n + 2];
                p4 = patch->vertices[base + n + n + 4];
                p5 = patch->vertices[base + n + n + 6];
                p6 = patch->vertices[base + n * 4 + 4];
                p7 = patch->vertices[base + n * 4 + 6];
                p8 = patch->vertices[base + n * 4 + 8];
                b0 = b1 = b2 = b3 = b4 = b5 = 0;
                // not at the height points: in the middle and last columns the colours lie two points earlier
                c0 = (const u8 *)patch->lit + (base << 2);
                c1 = (const u8 *)patch->lit + ((base + 2) << 2);
                c2 = (const u8 *)patch->lit + ((base + 4) << 2);
                c3 = (const u8 *)patch->lit + ((base + n * 2) << 2);
                c4 = (const u8 *)patch->lit + ((base + n * 2 + 2) << 2);
                c5 = (const u8 *)patch->lit + ((base + n * 2 + 4) << 2);
                c6 = (const u8 *)patch->lit + ((base + n * 4 + 2) << 2);
                c7 = (const u8 *)patch->lit + ((base + n * 4 + 4) << 2);
                c8 = (const u8 *)patch->lit + ((base + n * 4 + 6) << 2);
                for (k = 0; k < 3; k++) {
                    ADD_BEND(b0, 0, 1, 2);
                    ADD_BEND(b1, 0, 3, 6);
                    ADD_BEND(b2, 6, 7, 8);
                    ADD_BEND(b3, 2, 5, 8);
                    ADD_BEND(b4, 3, 4, 5);
                    ADD_BEND(b5, 1, 4, 7);
                }
                EDGE_BENDS
                if (EDGES_FLAT) {
                    MIDDLE_BENDS
                    if (MIDDLE_FLAT && b0 < 100 && b1 < 100 && b2 < 100 && b3 < 100 && b4 < 100 && b5 < 100) {
                        flat = start;
                        ((s16 *)patch->flat_indices)[flat++] = base;
                        ((s16 *)patch->flat_indices)[flat++] = base + n * 4 + 4;
                        ((s16 *)patch->flat_indices)[flat++] = base + 4;
                        ((s16 *)patch->flat_indices)[flat++] = base + n * 4 + 4;
                        ((s16 *)patch->flat_indices)[flat++] = base + n * 4 + 8;
                        ((s16 *)patch->flat_indices)[flat++] = base + 4;
                    }
                }
            }
        }
    patch->flat_index_count = flat;
    patch->origin = patch->box.min;
    PMemCopy(patch->shown, patch->lit, points * 4);
}
#undef ADD_BEND
#undef FLAT
#undef EDGES_FLAT
#undef MIDDLE_FLAT
#undef BEND
#undef MM
#undef EDGE_BENDS
#undef MIDDLE_BENDS
#undef MIDDLE_BEND
#undef ordinal

void Terrain::Load(s32 tiles_x, s32 tiles_z, s32 unit, s32 per_patch, const PAtlasTile *atlas, const s16 *map,
                    const u8 *turns, s32 atlas_size)
{
    CSceneManager::GetInstance()->camera->dirty = true;
    this->tiles_x = tiles_x;
    this->tiles_z = tiles_z;
    this->per_patch = per_patch;
    patches_x = tiles_x / per_patch;
    patches_z = tiles_z / per_patch;
    this->unit = unit;
    cell_size = IntToFix(unit);
    patch_units = per_patch * unit * 4;
    patch_size = IntToFix(patch_units);
    for (s32 i = 0; i < patch_count; i++)
        Terrain_RebuildChunkUnits(&patches[i]);
    patch_count = patches_x * patches_z;
    if (patches)
        delete[] patches;
    patches = 0;
    if (visible)
        delete[] visible;
    visible = 0;
    if (fog_points)
        delete[] fog_points;
    fog_points = 0;
    if (fog_colours)
        delete[] fog_colours;
    fog_colours = 0;
    if (fog_indices)
        delete[] fog_indices;
    fog_indices = 0;
    if (fog_indices_coarse)
        delete[] fog_indices_coarse;
    fog_indices_coarse = 0;
    if (fog_viewers)
        delete[] fog_viewers;
    fog_viewers = 0;
    if (fog_fade)
        delete[] fog_fade;
    fog_fade = 0;
    patches = new CTerrainPatch[patch_count];
    visible = new CTerrainPatch *[patch_count];
    PMemSet(visible, 0, patch_count * 4);
    s32 x, z;
    for (x = 0; x < patches_x; x++)
        for (z = 0; z < patches_z; z++) {
            CTerrainEOS_GeneratePatch(this, &patches[patches_z * x + z], x, z, atlas, map, turns, per_patch, 4, atlas_size);
            FillMappingCoordinatesForSecondTexture(&patches[patches_z * x + z]);
        }
    fog_nz = tiles_z + 1;
    fog_nx = tiles_x + 1;
    fog_spacing = this->unit << 2;
    s32 count = fog_nz * fog_nx;
    fog_points = new PVector3[count];
    fog_colours = new u8[count * 4];
    fog_indices = new u16[(fog_nx - 1) * (fog_nz * 6 - 6)];
    fog_index_count_coarse = (fog_nz >> 2) * (fog_nx >> 2) * 6;
    fog_indices_coarse = new u16[fog_index_count_coarse];
    fog_viewers = new u8[count];
    fog_fade = new u8[count];
    PMemSet(fog_viewers, 0, count);
    PMemSet(fog_fade, 0, count);
    fog_box.Zero();
    for (x = 0; x < fog_nx; x++)
        for (z = 0; z < fog_nz; z++) {
            s32 at = fog_nz * x + z;
            // every other line of points is set half a step aside, and the far edge is drawn out past the map
            if (((x % 2 == 0) & (z != 0)) && fog_nz - 1 != z)
                fog_points[at].x = FIXED(fog_spacing * x + fog_spacing * -0.5f);
            else
                fog_points[at].x = x * IntToFix(fog_spacing);
            fixed px = fog_points[at].x;
            fog_points[at].z = FIXED((float)(fog_nz - 1 == z ? fog_spacing * (fog_nz + 2) : fog_spacing * z));
            s32 spacing = fog_spacing;
            if (x == 0 || z == 0 || fog_nx - 1 == x || fog_nz - 1 == z)
                fog_points[at].y = IntToFix(25);
            else
                fog_points[at].y = FIXED(7.5);
            AddPoint(fog_box, px, fog_points[at].y, FIXED((float)(spacing * z)));
            fog_colours[at * 4] = 0;
            fog_colours[at * 4 + 1] = 0;
            fog_colours[at * 4 + 2] = 0;
            fog_colours[at * 4 + 3] = ALPHA_FOGGED;
        }
    GenerateFOWRec(fog_indices, 0, fog_nx - 1, fog_nz - 1, 0, 0);
    GenerateSmFOW(fog_indices_coarse);
    fog_index_count = (fog_nx - 1) * (fog_nz * 6 - 6);
    if (height_pixels)
        delete[] height_pixels;
    height_pixels = 0;
}

void CTerrainPatch::Update(s32 ms)
{
    CEntity *entity;
    for (CListIterator<CEntity *> it(entities); it.Take(&entity);) {
        if (entity)
            entity->Update(ms);
    }
    for (CListIterator<CEntity *> it(bridges); it.Take(&entity);) {
        if (entity)
            entity->Update(ms);
    }
}

#define INDEX(i) ((const s16 *)indices)[i]
#define AT(v, axis) ((fixed *)&v)[axis]

// where a ray meets this patch: what stands on it and the bridges over it, else the drawn ground
s32 CTerrainPatch::RayHit(const PVector3 &from, const PVector3 &direction, s32 limit, u32 mask, PickHit *hit)
{
    if (box.IntersectRay(from, direction, 0) >= IntToFix(2))
        return false;
    PVector3 a, b, c, start, end, normal, point;
    PFloat3 ab, ac, p0, p1, p2, n;
    u8 found = 0;
    if (mask & 8) {
        CListIterator<CEntity *> it(entities);
        CEntity *entity;
        for (; it.Read(&entity); it.Advance())
            if (it.Get()->IsEntity()) {
                PickHit near;
                if (it.Get()->RayHit(from, direction, hit->distance, mask, &near) && near.distance < hit->distance) {
                    hit->distance = near.distance;
                    hit->at = near.at;
                    hit->layer = near.layer;
                    hit->entity = it.Get();
                    hit->hit = 3;
                    found = true;
                }
            }
        s32 count = decks.getLength();
        for (s32 i = 0; i < count; i++) {
            PickHit near;
            if (((CEntity *)decks[i])->RayHit(from, direction, hit->distance, mask, &near)
                && near.distance < hit->distance) {
                hit->distance = near.distance;
                hit->at = near.at;
                hit->layer = near.layer;
                hit->entity = (CEntity *)decks[i];
                hit->hit = 4;
                found = true;
            }
        }
    }
    if ((mask & 4) && !found) {
        start = from;
        end = start + direction;
        s32 t, axis;
        fixed plane, above, below;
        s32 triangles = index_count / 3;
        for (t = 0; t < triangles; t++) {
            s32 i0 = t * 3, i1 = t * 3 + 1, i2 = t * 3 + 2;
            a.x = FIXED(vertices[INDEX(i0)].x);
            a.y = FIXED(vertices[INDEX(i0)].y);
            a.z = FIXED(vertices[INDEX(i0)].z);
            b.x = FIXED(vertices[INDEX(i2)].x);
            b.y = FIXED(vertices[INDEX(i2)].y);
            b.z = FIXED(vertices[INDEX(i2)].z);
            c.x = FIXED(vertices[INDEX(i1)].x);
            c.y = FIXED(vertices[INDEX(i1)].y);
            c.z = FIXED(vertices[INDEX(i1)].z);
            p0 = vertices[INDEX(i0)];
            p1 = vertices[INDEX(i2)];
            p2 = vertices[INDEX(i1)];
            ab = SubFloat(p1, p0);
            ac = SubFloat(p2, p0);
            n = CrossProductFloat(ab, ac);
            normal.x = FIXED(n.x);
            normal.y = FIXED(n.y);
            normal.z = FIXED(n.z);
            plane = PVector3_Dot(&normal, &a);
            above = PVector3_Dot(&start, &normal) - plane;
            below = PVector3_Dot(&end, &normal) - plane;
            if (above <= 0)
                continue;
            if (below > 0)
                continue;
            point = start + (end - start) * FixDiv(above, above - below);
            fixed nx = Abs(normal.x), most = Abs(normal.y);
            if (nx > most) {
                most = nx;
                axis = 0;
            } else {
                axis = 1;
            }
            fixed nz = Abs(normal.z);
            if (most < nz)
                axis = 2;
            const s32 u = (axis + 1) % 3;
            const s32 v = (axis + 2) % 3;
            fixed e0 = FixMul(AT(a, u) - AT(point, u), AT(a, v) - AT(b, v)) - FixMul(AT(a, v) - AT(point, v), AT(a, u) - AT(b, u));
            fixed e1 = FixMul(AT(b, u) - AT(point, u), AT(b, v) - AT(c, v)) - FixMul(AT(b, v) - AT(point, v), AT(b, u) - AT(c, u));
            fixed e2 = FixMul(AT(c, u) - AT(point, u), AT(c, v) - AT(a, v)) - FixMul(AT(c, v) - AT(point, v), AT(c, u) - AT(a, u));
            if (AT(normal, axis) > 0) {
                if (e0 > 0 || e1 > 0 || e2 > 0)
                    continue;
            } else {
                if (e0 < 0 || e1 < 0 || e2 < 0)
                    continue;
            }
            PVector3 to = point - from;
            float distance = to.LengthSafe();
            if (distance < hit->distance) {
                hit->distance = distance;
                hit->at = point;
                hit->layer = 0;
                hit->entity = 0;
                hit->hit = 2;
                found = true;
            }
        }
    }
    return found;
}
#undef INDEX
#undef AT

u32 Utils_RgbToAbgr(u32 colour, u32 alpha)
{
    return (colour & 0xff00) | (colour >> 16 & 0xff) | (colour & 0xff) << 16 | alpha << 24;
}

// weight parts in 256 of a, the rest of b, byte by byte
u32 Utils_CombineColors(u32 a, u32 b, u8 weight)
{
    u32 rest = 256 - weight;
    u32 alpha = ((a >> 24) * weight + (b >> 24) * rest) >> 8;
    u32 red = (((a & 0xff0000) >> 16) * weight + ((b & 0xff0000) >> 16) * rest) >> 8;
    u32 blue = ((a & 0xff) * weight + (b & 0xff) * rest) >> 8;
    u32 green = (((a & 0xff00) >> 8) * weight + ((b & 0xff00) >> 8) * rest) >> 8;
    return alpha << 24 | red << 16 | blue | green << 8;
}

PFloat3 CrossProductFloat(const PFloat3 &a, const PFloat3 &b)
{
    PFloat3 out;
    out.x = a.y * b.z - a.z * b.y;
    out.y = a.z * b.x - a.x * b.z;
    out.z = a.x * b.y - a.y * b.x;
    return out;
}

s32 CTerrainPatch::Render(GLES *gl)
{
    return 0;
}

s32 CTerrainPatch::GetID()
{
    return id;
}

s32 CTerrainPatch::GetParent()
{
    return chunk;
}

