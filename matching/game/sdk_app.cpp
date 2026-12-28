// Small things the application object asks for, and the font record.
#include "sprites.h"
#include "sdk.h"

void SDKMIDlet::freeSDK()
{
    if (text) {
        delete text;
        text = 0;
    }
}

void SDKMIDlet::loadSDK()
{
    if (!text) {
        text = new TextSystem;
        text->language = -1;
    }
}

const char *SDKMIDlet_GetPropertiesPath()
{
    return "";
}

s32 SDKConfig_getMaxFPS()
{
    return 30;
}

Font::~Font()
{
    if (!data) return;
    deleteArrFunc(data->header);
    deleteArrFunc(data->cache);
    deleteArrFunc(data->codes);
    deleteArrFunc(data->glyphs);
    deleteArrFunc(data->widths);
    if (data->v1c) delete (u8 *)data->v1c;
    if (data) {
        delete data;
        data = 0;
    }
}

void Font_Alloc(Font *font)
{
    font->data = new FontData;
}
