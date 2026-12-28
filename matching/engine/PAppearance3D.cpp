#include "pappearance.h"

#define SWITCH(bit, on, off) \
    if ((now.flags & bit) != (set & bit)) { \
        if (set & bit) { \
            now.flags |= bit; \
            on; \
        } else { \
            now.flags ^= bit; \
            off; \
        } \
        if (set == now.flags) \
            return; \
    }

void PAppearance3D::Update(GLES *gl, PRenderState3D &now, PTextureManager *textures) const
{
    u32 set = flags;
    set &= 0x7fffffff;
    const PMaterial3D *m = material;
    if (m) {
        set |= m->flags;
        if (!(set & LIGHTING))
            set &= ~15;
    }
    if (set & COLOR) {
        set ^= COLOR;
        gl->glColor4x(material->diffuse[0], material->diffuse[1], material->diffuse[2], material->diffuse[3]);
    }
    if (set == now.flags) {
        if (texture) {
            if (textures)
                textures->SetTexture(texture);
            else
                gl->glBindTexture(GL_TEXTURE_2D, texture);
        }
        return;
    }
    if (texture && (set & TEXTURE)) {
        if (textures)
            textures->SetTexture(texture);
        else
            gl->glBindTexture(GL_TEXTURE_2D, texture);
        if (!(now.flags & TEXTURE)) {
            now.flags |= TEXTURE;
            gl->glEnable(GL_TEXTURE_2D);
            if (set == now.flags)
                return;
        }
    } else if (now.flags & TEXTURE) {
        now.flags ^= TEXTURE;
        gl->glDisable(GL_TEXTURE_2D);
        if (set == now.flags)
            return;
    }
    SWITCH(CULL, gl->glEnable(GL_CULL_FACE), gl->glDisable(GL_CULL_FACE))
    SWITCH(DEPTH, gl->glEnable(GL_DEPTH_TEST), gl->glDisable(GL_DEPTH_TEST))
    SWITCH(PERSPECTIVE, gl->glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST), gl->glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_FASTEST))
    SWITCH(ALPHA_TEST, gl->glEnable(GL_ALPHA_TEST), gl->glDisable(GL_ALPHA_TEST))
    if ((now.flags & BLEND) != (set & BLEND)) {
        if (set & BLEND) {
            now.flags |= BLEND;
            if (blend != now.blend) {
                now.blend = blend;
                gl->glBlendFunc(blendFrom, blendTo);
            }
            gl->glEnable(GL_BLEND);
        } else {
            now.flags &= ~BLEND;
            gl->glDisable(GL_BLEND);
        }
        if (set == now.flags)
            return;
    } else if ((now.flags & BLEND) && now.blend != blend && blend) {
        now.blend = blend;
        gl->glBlendFunc(blendFrom, blendTo);
        if (set == now.flags)
            return;
    }
    SWITCH(SMOOTH, gl->glShadeModel(GL_SMOOTH), gl->glShadeModel(GL_FLAT))
    if ((now.flags & FOG) != (set & FOG)) {
        if (set & FOG) {
            now.flags |= FOG;
            gl->glEnable(GL_FOG);
        } else {
            now.flags ^= FOG;
            gl->glDisable(GL_FOG);
        }
    }
    if (set & LIGHTING) {
        if (set & 15)
            Materials(gl, set);
        if (!(now.flags & LIGHTING)) {
            now.flags |= LIGHTING;
            gl->glEnable(GL_LIGHTING);
        }
    } else if (now.flags & LIGHTING) {
        now.flags ^= LIGHTING;
        gl->glDisable(GL_LIGHTING);
    }
}

void PAppearance3D::Set(GLES *gl, PTextureManager *textures) const
{
    u32 set = flags;
    set &= 0x7fffffff;
    const PMaterial3D *m = material;
    if (m) {
        set |= m->flags;
        if (!(set & LIGHTING))
            set &= ~15;
    }
    u32 lit = set & LIGHTING;
    if (lit && (set & 15)) {
        Materials(gl, set);
        gl->glEnable(GL_LIGHTING);
    } else
        gl->glDisable(GL_LIGHTING);
    if (set & COLOR)
        gl->glColor4x(material->diffuse[0], material->diffuse[1], material->diffuse[2], material->diffuse[3]);
    if (texture && (set & TEXTURE)) {
        if (textures)
            textures->SetTexture(texture);
        else
            gl->glBindTexture(GL_TEXTURE_2D, texture);
        gl->glEnable(GL_TEXTURE_2D);
    } else
        gl->glDisable(GL_TEXTURE_2D);
    if (set & CULL)
        gl->glEnable(GL_CULL_FACE);
    else
        gl->glDisable(GL_CULL_FACE);
    if (set & DEPTH)
        gl->glEnable(GL_DEPTH_TEST);
    else
        gl->glDisable(GL_DEPTH_TEST);
    if (set & PERSPECTIVE)
        gl->glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);
    else
        gl->glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_FASTEST);
    if (set & ALPHA_TEST)
        gl->glEnable(GL_ALPHA_TEST);
    else
        gl->glDisable(GL_ALPHA_TEST);
    if (set & SMOOTH)
        gl->glShadeModel(GL_SMOOTH);
    else
        gl->glShadeModel(GL_FLAT);
    if (set & BLEND) {
        gl->glEnable(GL_BLEND);
        if (blendFrom)
            gl->glBlendFunc(blendFrom, blendTo);
    } else
        gl->glDisable(GL_BLEND);
    if (set & FOG)
        gl->glEnable(GL_FOG);
    else
        gl->glDisable(GL_FOG);
}
