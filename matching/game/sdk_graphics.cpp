// Small helpers of the SDK's drawing layer.
#include "hud.h"
#include "sprites.h"
#include "text.h"
#include "sdk.h"

Font *SDKImpl_loadFontChunk(TextSystem *text, const u8 *data);

extern "C" s32 abs(s32);

bool Rectangle_EmptyIntersection(const HudRect &a, const HudRect &b)
{
    if (a.x1 < b.x0) return true;
    if (a.x0 > b.x1 || a.y0 > b.y1) return true;
    return a.y1 < b.y0;
}

u32 sqrti(u32 v)
{
    s32 root = (s32)(v + 1) >> 1;
    s32 last = (s32)(v + 1) >> 1;
    for (;;) {
        s32 next = ((s32)v / root + root) >> 1;
        s32 step = abs(next - root);
        if (last <= step) break;
        root = next;
        last = step;
    }
    return root;
}

Vec2i Vec2_Divide(const Vec2i &v, s32 by)
{
    s32 y = v.y / by;
    Vec2i result;
    result.x = v.x / by;
    result.y = y;
    return result;
}

SDKGraphics *SDKUtils_createGraphics(void *canvas)
{
    return new SDKGraphics(canvas);
}

Image *SDKUtils_createImage(void *data, s32 a, s32 size)
{
    return new Image(data, a, size);
}

Image *SDKUtils_createImage(InStream *in)
{
    u8 *data = (u8 *)newArrFunc(1, in->getLength());
    in->read(data, 0, in->getLength());
    Image *image = new Image(data, 0, ((s32 *)data)[-1]);
    deleteArrFunc(data);
    return image;
}

Font *SDKUtils_loadFont(Image *image, const s8 *data)
{
    Font *font = SDKImpl_loadFontChunk(g_MIDlet->text, (const u8 *)data);
    font->data->image = image;
    return font;
}
