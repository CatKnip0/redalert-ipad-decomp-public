// The camera: scrolling, zoom, following, projection. In the order of the original addresses.
#include "camera.h"

struct FingerPoint { s32 x, y; };

// In the original an inline function of the class: it comes out behind the others.
inline void CCamera::SetLookAt(const PVector3 &look_at)
{
    forward = look_at - eye;
    forward.Normalize2();
    right = -Cross(AXIS_Y, forward);
    right.Normalize2();
    up = Cross(right, forward);
    up.Normalize2();
    dirty = true;
    fixed angle = PAcos(Dot(-AXIS_Y, forward));
    base_pitch = angle * 360;
    min_pitch = angle * 360 - FIXED(15);
}

s32 g_ScriptCameraSpeed;                // units a second

CCamera::CCamera(GLES *gl)
    : zoom_height(0x3ccccc), v08(0x3ccccc), v0c(1), base_pitch(0), min_pitch(0), eye((const PVector3 &)ZERO_PLAIN), forward(AXIS_Z), up(AXIS_Y),
      right(-AXIS_X)
{
    target_x = target_z = follow_slot = -1; dirty = false; (ConstVector &)move_direction = ZERO_PLAIN; dragged = false;
    view_width = 0;
    view_height = 0;
    clamp_height = 0;
    move_state = 0;
    follow_dx = 0;
    follow_dz = 0;
    this->gl = gl;
    mode = CAMERA_FREE;
    drag_x = 0;
    drag_divisor = 0;
    drag_z = 0;
    zoom_done = 0;
    g_ScriptCameraSpeed = 20;
}

void CCamera::SetState(s32 to)
{
    mode = to;
}

void CCamera::PanAlongRight(fixed by)
{
    PVector3 left = -right;
    PVector3 step = left * by;
    eye.x += step.x;
    eye.y += step.y;
    eye.z += step.z;
    if (Abs(by) > 0x1999)
        dirty = true;
}

// a scripted move; false when there is none or the point is reached
bool CCamera::CameraMove()
{
    if (target_x == -1 && target_z == -1)
        return false;
    fixed left = Abs(eye.x - target_x) + Abs(eye.z - target_z);
    s64 step = FixMul(g_ScriptCameraSpeed << 16, g_FrameDtSeconds);
    if (left < FixMul(step, 0x16a09)) {
        if (mode == CAMERA_MOVE)
            move_state = 2;
        target_x = -1;
        target_z = -1;
        return false;
    }
    fixed x = FixMul(step, move_direction.x), z = FixMul(step, move_direction.z);
    eye.x += x;
    eye.z += z;
    if (Abs(x) > 0x1999 || Abs(z) > 0x1999)
        dirty = true;
    return true;
}

void CCamera::GetRayIntersectWithHXOZ(PVector3 *at, PVector3 from, PVector3 direction, fixed height)
{
    at->x = from.x + (s64)(clamp_height - (s64)from.y) * direction.x / direction.y;
    at->y = clamp_height;
    at->z = from.z + (s64)(clamp_height - (s64)from.y) * direction.z / direction.y;
}

#define LOAD(member) PMemCopy(&member, from, sizeof(member)); from += sizeof(member)
void CCamera::LoadCameraMembers(CStream *stream)
{
    u8 buffer[4096];
    s32 size = 0;
    stream->Read(&size, 4);
    stream->Read(buffer, size);
    const u8 *from = buffer;
    LOAD(zoom_height);
    LOAD(v08);
    LOAD(v0c);
    LOAD(base_pitch);
    LOAD(min_pitch);
    LOAD(height_delta);
    LOAD(eye);
    LOAD(corners);
    LOAD(view_box.min);
    LOAD(view_box.max);
    LOAD(ground_box.min);
    LOAD(ground_box.max);
    LOAD(forward);
    LOAD(up);
    LOAD(right);
    dirty = true;
    LOAD(dragged);
    LOAD(drag_x);
    LOAD(drag_z);
    LOAD(drag_divisor);
    LOAD(drag_speed);
    LOAD(target_x);
    LOAD(target_z);
    LOAD(move_direction);
    LOAD(follow_slot);
    LOAD(mode);
    LOAD(followed_x);
    LOAD(followed_z);
    LOAD(planes);
    LOAD(near);
    LOAD(far);
    LOAD(half_angle_x);
    LOAD(aspect);
    LOAD(half_height);
    LOAD(half_width);
    LOAD(id);
    LOAD(projection_inverse);
    LOAD(view_inverse);
    LOAD(projection);
    LOAD(view);
    LOAD(view_width);
    LOAD(view_height);
    LOAD(clamp_height);
    LOAD(origin_x);
    LOAD(origin_z);
    LOAD(zoom_done);
    LOAD(zoom_from);
    LOAD(zoom_to);
    LOAD(move_state);
    LOAD(follow_dx);
    LOAD(follow_dz);
    LOAD(g_ScriptCameraSpeed);
}

#define SAVE(member) to = (u8 *)PMemCopy(to, &member, sizeof(member))
u16 CCamera::SaveCameraMembers(CStream *stream, u16 crc)
{
    u8 buffer[4096];
    u8 *to = buffer;
    SAVE(zoom_height);
    SAVE(v08);
    SAVE(v0c);
    SAVE(base_pitch);
    SAVE(min_pitch);
    SAVE(height_delta);
    SAVE(eye);
    SAVE(corners);
    SAVE(view_box.min);
    SAVE(view_box.max);
    SAVE(ground_box.min);
    SAVE(ground_box.max);
    SAVE(forward);
    SAVE(up);
    SAVE(right);
    SAVE(dragged);
    SAVE(drag_x);
    SAVE(drag_z);
    SAVE(drag_divisor);
    SAVE(drag_speed);
    SAVE(target_x);
    SAVE(target_z);
    SAVE(move_direction);
    SAVE(follow_slot);
    SAVE(mode);
    SAVE(followed_x);
    SAVE(followed_z);
    SAVE(planes);
    SAVE(near);
    SAVE(far);
    SAVE(half_angle_x);
    SAVE(aspect);
    SAVE(half_height);
    SAVE(half_width);
    SAVE(id);
    SAVE(projection_inverse);
    SAVE(view_inverse);
    SAVE(projection);
    SAVE(view);
    SAVE(view_width);
    SAVE(view_height);
    SAVE(clamp_height);
    SAVE(origin_x);
    SAVE(origin_z);
    SAVE(zoom_done);
    SAVE(zoom_from);
    SAVE(zoom_to);
    SAVE(move_state);
    SAVE(follow_dx);
    SAVE(follow_dz);
    SAVE(g_ScriptCameraSpeed);
    s32 size = to - buffer, saved = size;
    stream->Write(&saved, 4);
    crc = Crc16_Update(&saved, 4, crc);
    stream->Write(buffer, size);
    return Crc16_Update(buffer, size, crc);
}

// a point on the near plane under a pixel
void CCamera_GetRayPoint(CCamera *camera, s32 x, s32 y, PVector3 *to)
{
    Vec4 v;
    v.x = IntToFix(x * 2) / camera->view_width - FIXED(1);
    v.y = FIXED(1) - IntToFix(y * 2) / camera->view_height;
    v.z = 0;
    v.w = FIXED(1);
    Utils_MulM4x4V4(&camera->projection_inverse, &v);
    Utils_NormalizeV4byW(&v);
    Utils_MulM4x4V4(&camera->view_inverse, &v);
    to->x = v.x;
    to->y = v.y;
    to->z = v.z;
}

void CCamera_GetScreenCoordinatesOfWorldPoint(CCamera *camera, const PVector3 *at, ScreenPoint *screen)
{
    Vec4 v;
    v.x = at->x;
    v.y = at->y;
    v.z = at->z;
    v.w = FIXED(1);
    Utils_MulM4x4V4(&camera->view, &v);
    Utils_MulM4x4V4(&camera->projection, &v);
    Utils_NormalizeV4byW(&v);
    screen->x = FixToInt(camera->view_width * ((v.x + FIXED(1)) / 2));
    screen->y = FixToInt(camera->view_height * ((FIXED(1) - v.y) / 2));
}

void CCamera::UpdateFollowEntity2()
{
    CEntity *entity = Level_GetEntity(follow_slot);
    if (entity && entity->GetLife() > 0) {
        eye.x = entity->position.x - follow_dx;
        eye.z = entity->position.z - follow_dz;
        followed_x = entity->waypoint->x;
        followed_z = entity->waypoint->z;
        dirty = true;
        return;
    }
    follow_slot = -1;
    target_x = followed_x + origin_x;
    target_z = followed_z + origin_z;
    move_direction.x = target_x - eye.x;
    move_direction.z = target_z - eye.z;
    move_direction.Normalize();
    mode = CAMERA_MOVE;
}

void CCamera::UpdateFollowEntity()
{
    CEntity *entity = Level_GetEntity(follow_slot);
    target_x = entity->position.x + origin_x;
    target_z = entity->position.z + origin_z;
    move_direction.x = target_x - eye.x;
    move_direction.z = target_z - eye.z;
    move_direction.Normalize();
}

// a scripted zoom: feeds the pinch value until the whole amount has been given
void CCamera::UpdateCameraZooming()
{
    zoom_done += FixDiv(zoom_to - zoom_from, IntToFix(100));
    if (Abs(zoom_done) > IntToFix(25))
        return;
    if (Abs(zoom_done) > Abs(zoom_from))
        return;
    CKeyController_GetInstance()->zoom = zoom_done;
}

// the near and the far plane are left out
bool CCamera::TestAabb(PAABB3 box)
{
    for (s32 i = 2; i < 6; i++)
        if (PAABB3_IntersectPlane(&box, &planes[i].normal, planes[i].distance) > 0)
            return false;
    return true;
}

void CCamera::SetFrustum(fixed far, bool square)
{
    gl->glMatrixMode(0x1701);
    gl->glLoadIdentity();
    if (square)
        gl->glFrustumx(-half_width, half_width, -half_width, half_width, near, far);
    else
        gl->glFrustumx(-half_width, half_width, -half_height, half_height, near, far);
}

void CCamera_SetupFrustrum(CCamera *camera, const ScreenSize *view, fixed near, fixed far, fixed half_angle, GLES *gl)
{
    fixed aspect = FixDiv(IntToFix(view->height), IntToFix(view->width));
    camera->half_angle_x = half_angle;
    camera->near = near;
    camera->far = far;
    camera->aspect = aspect;
    camera->view_width = view->width;
    camera->view_height = view->height;
    camera->half_width = FixMul(PTan(half_angle / 360), near);
    camera->half_height = FixMul(camera->half_width, aspect);
    camera->gl->glMatrixMode(0x1701);
    camera->gl->glLoadIdentity();
    camera->gl->glFrustumx(-camera->half_width, camera->half_width, -camera->half_height, camera->half_height, camera->near, camera->far);
    gl->glGetFixedv(0xba7, camera->projection.m);
#define M(i) camera->projection.m[i]
    fixed a = M(0), b = M(5), c = M(10), e = M(14), d = M(11);
#undef M
    PMemSet(&camera->projection_inverse, 0, sizeof(Matrix4));
    camera->projection_inverse.m[0] = FixDiv(FIXED(1), a);
    camera->projection_inverse.m[5] = FixDiv(FIXED(1), b);
    camera->projection_inverse.m[14] = FixDiv(FIXED(1), d);
    camera->projection_inverse.m[11] = FixDiv(FIXED(1), e);
    camera->projection_inverse.m[15] = FixDiv(-c, FixMul(d, e));
    camera->gl->glMatrixMode(0x1700);
}

void CCamera::Yaw(fixed degrees)
{
    PMatrix3D matrix;
    matrix.SetupRotateY(degrees);
    matrix.TransformPoint(&forward);
    matrix.TransformPoint(&up);
    matrix.TransformPoint(&right);
    forward.Normalize2();
    up.Normalize2();
    right.Normalize2();
    if (Abs(degrees) > 0x28f)
        dirty = true;
}

CCamera::~CCamera()
{
}

void CCamera::DoZooming(s32 to, s32 from)
{
    zoom_done = 0;
    zoom_from = IntToFix(from);
    zoom_to = IntToFix(to);
    mode = CAMERA_ZOOM;
}

void CCamera::DoFollowEntity(s32 slot)
{
    follow_slot = slot;
    origin_z = IntToFix(205);
    origin_x = IntToFix(-15);
    CTerrainSceneNode_ConvertPosition(CSceneManager::GetInstance()->world, &origin_x, &origin_z);
    mode = CAMERA_FOLLOW;
}

void CCamera::DoScroll(s32 x, s32 z)
{
    fixed oz, ox;
    oz = IntToFix(205);
    ox = IntToFix(-15);
    CTerrainSceneNode_ConvertPosition(CSceneManager::GetInstance()->world, &ox, &oz);
    x += ox;
    z += oz;
    target_x = x;
    target_z = z;
    move_direction.x = x - eye.x;
    move_direction.z = z - eye.z;
    move_direction.Normalize();
    mode = CAMERA_MOVE;
}

void CCamera::DoJump(s32 x, s32 z)
{
    fixed oz, ox;
    oz = IntToFix(205);
    ox = IntToFix(-15);
    CTerrainSceneNode_ConvertPosition(CSceneManager::GetInstance()->world, &ox, &oz);
    x += ox;
    z += oz;
    mode = CAMERA_JUMP;
    eye.x = x;
    eye.z = z;
    dirty = true;
}

void CCamera::DoFollowEntity2(s32 slot)
{
    follow_slot = slot;
    CEntity *entity = Level_GetEntity(slot);
    follow_dx = entity->position.x - eye.x;
    follow_dz = entity->position.z - eye.z;
    mode = CAMERA_FOLLOW_KEEP;
}

void CCamera::Init()
{
    eye.x = FIXED(20);
    eye.z = FIXED(128);
    eye.y = 0x3ccccc;
    dirty = true;
    SetLookAt(PVector3(FIXED(30), FIXED(-82.2), 0));
    dirty = true;
    v0c = 1;
    v08 = zoom_height = 0x3ccccc;
    height_delta = 0;
}

void CCamera::Zoom(fixed by)
{
    height_delta = eye.y;
    PVector3 step = forward * by;
    eye.x += step.x;
    eye.y += step.y;
    eye.z += step.z;
    height_delta = eye.y - height_delta;
    if (Abs(by) > 0x1999)
        dirty = true;
}

void CCamera::PanAlongForward(fixed by)
{
    PVector3 flat = forward;
    flat.y = 0;
    flat.Normalize();
    PVector3 step = flat * by;
    eye.x += step.x;
    eye.y += step.y;
    eye.z += step.z;
    if (Abs(by) > 0x1999)
        dirty = true;
}

// every frame: a part of what is left of the drag, more of it the further there is to go
void CCamera::UpdatePos(s32 ms)
{
    if (drag_x == 0 && drag_z == 0)
        return;
    {
    if (mode == CAMERA_FREE) {
    fixed ax = Abs(drag_x), az = Abs(drag_z);
    fixed far = az >= ax ? az : ax;
    fixed divisor;
    if (far > FIXED(15))
        divisor = FIXED(5);
    else if (far >= FIXED(1))
        divisor = FixMul(far - FIXED(1), 0x4924) + FIXED(1);
    else
        divisor = FIXED(1);
    if (divisor >= drag_divisor)
        drag_divisor = divisor;
    else
        divisor = drag_divisor;
    if (drag_x) {
        fixed by = ax > 0x1999 ? divisor : FIXED(1);
        fixed step = FixDiv(drag_x, by);
        PanAlongRight(step);
        drag_x -= step;
    }
    if (drag_z) {
        fixed by = az > 0x1999 ? divisor : FIXED(1);
        fixed step = FixDiv(drag_z, by);
        PanAlongForward(step);
        drag_z -= step;
    }
    if (!drag_x && !drag_z)
        drag_divisor = 0;
    } else {
        drag_x = 0; drag_z = 0; drag_divisor = 0;
    }
    }
}

// a finger moved by dx, dy pixels
void CCamera::AccumulateDrag(FingerPoint by, bool at_once)
{
    if (by.x == 0)
        if (by.y == 0)
            return;
    fixed px = IntToFix(by.x);
    s32 width = view_width, height = view_height;
    fixed py = IntToFix(by.y);
    fixed zoom = zoom_height;
    if (at_once) {
        PanAlongForward(py);
        PanAlongRight(px);
        return;
    }
    zoom = FixDiv(zoom, 0x55cccd);
    fixed x = FixMul(zoom, FixMul(FixDiv(px, IntToFix(width)), IntToFix(600)));
    fixed y = FixMul(zoom, FixMul(FixDiv(py, IntToFix(height)), IntToFix(600)));
    fixed far = Abs(y) > Abs(x) ? Abs(y) : Abs(x);
    fixed speed;
    if (far > IntToFix(50))
        speed = 0x9999;
    else if (far < IntToFix(2))
        speed = 0x8000;
    else
        speed = FixMul(far - IntToFix(2), 0x88) + 0x8000;
    drag_speed = speed;
    drag_z += FixMul(y, speed);
    drag_x += FixMul(x, speed);
    dragged = true;
}

void CCamera::Pitch(fixed degrees)
{
    PMatrix3D matrix;
    PVector3 axis = -right;
    matrix.SetupRotate(degrees, axis.x, axis.y, axis.z);
    matrix.TransformPoint(&forward);
    matrix.TransformPoint(&up);
    matrix.TransformPoint(&right);
    forward.Normalize2();
    up.Normalize2();
    right.Normalize2();
    if (Abs(degrees) > 0x28f)
        dirty = true;
}

// looks down, turned up by the pitch
void CCamera::SetPitch(fixed pitch)
{
    PMatrix3D matrix;
    pitch = MIN(pitch, FIXED(180));
    pitch = MAX(pitch, 0);
    matrix.SetupRotate(pitch, right.x, right.y, right.z);
    forward = Transform(matrix, -AXIS_Y);
    up = Cross(right, forward);
    forward.Normalize2();
    up.Normalize2();
    right.Normalize2();
    dirty = true;
}

// the pinch sets the height over the ground in view; above the usual height the camera looks more to the front
void CCamera::UpdateHeight()
{
    PVector3 flat = forward;
    flat.y = 0;
    fixed slope = PTan(PAcos(Dot(forward, -AXIS_Y)));
    PVector3 centre = eye + flat * FixMul(slope, eye.y);
    CKeyController *keys = CKeyController_GetInstance();
    fixed zoom = keys->zoom;
    s32 step = v0c;
    if (zoom == 0) {
        zoom_height = v08;
    } else {
        fixed now = zoom_height, wanted = now + zoom;
        if (wanted < 0x23cccc) {
            zoom = 0x23cccc - now;
            v08 = 0x23cccc;
        } else if (wanted > 0x55cccd) {
            zoom = 0x55cccd - now;
            v08 = 0x55cccd;
        } else {
            v08 = wanted;
        }
        if (v08 < 0x304ccc)
            step = 0;
        else if (v08 >= 0x494cce)
            step = 2;
        else
            step = 1;
    }
    if (v0c != step) {
        v0c = step;
        Level_UpdateLOD(step);
    }
    keys->zoom = zoom;
    fixed ground = CTerrainSceneNode_GetHeight(CSceneManager::GetInstance()->world, &centre, 0);
    fixed height = ground + zoom_height;
    fixed highest = height + 0x55cccd;
    height += keys->zoom;
    fixed lowest = ground + 0x23cccc;
    height = height > highest ? highest : height < lowest ? lowest : height;
    height_delta = eye.y;
    if (Abs(height - centre.y) <= 0x3333) {
        eye.y = height;
    } else {
        eye.y += (height - eye.y) / 8;
        dirty = true;
    }
    height_delta = eye.y - height_delta;
    if (height_delta != 0) {
        if (eye.y <= 0x3ccccc) {
            SetPitch(base_pitch);
        } else {
            fixed above = eye.y - 0x3ccccc;
            fixed pitch = base_pitch - FixMul(above, 0x9999);
            SetPitch(MAX(pitch, min_pitch));
        }
    }
}

void CCamera::FillFrustrum(FrustumPlane *planes)
{
    PMatrix3D matrix;
    planes[0].normal = -forward;
    planes[0].distance = Dot(planes[0].normal, eye + forward * near);
    planes[1].normal = forward;
    planes[1].distance = Dot(planes[1].normal, eye + forward * far);
    matrix.SetupRotate(-half_angle_x - 0x11999, up.x, up.y, up.z);
    Rotate(matrix, planes[2].normal, right);
    planes[2].distance = Dot(planes[2].normal, eye);
    matrix.SetupRotate(half_angle_x + 0x11999, up.x, up.y, up.z);
    Rotate(matrix, planes[3].normal, -right);
    planes[3].distance = Dot(planes[3].normal, eye);
    fixed ratio = aspect + 0x1999;
    matrix.SetupRotate(FixMul(half_angle_x, ratio), right.x, right.y, right.z);
    Rotate(matrix, planes[4].normal, up);
    planes[4].distance = Dot(planes[4].normal, eye);
    matrix.SetupRotate(FixMul(-half_angle_x, ratio), right.x, right.y, right.z);
    Rotate(matrix, planes[5].normal, -up);
    planes[5].distance = Dot(planes[5].normal, eye);
}

s32 CCamera::Render(GLES *to)
{
    gl->glViewport(0, 0, view_width, view_height);
    SetFrustum(far, false);
    gl->glMatrixMode(0x1700);
    gl->glLoadIdentity();
    PVector3 at = eye + forward;
    gl->gluLookAtx(eye.x, eye.y, eye.z, at.x, at.y, at.z, up.x, up.y, up.z);
    to->glGetFixedv(0xba6, view.m);
    PMemSet(&view_inverse, 0, sizeof(view_inverse));
    for (s32 i = 0; i < 3; i++)
        for (s32 k = 0; k < 3; k++)
            view_inverse.m[i * 4 + k] = view.m[k * 4 + i];
    Vec4 moved;
    moved.x = -view.m[12];
    moved.y = -view.m[13];
    moved.z = -view.m[14];
    Utils_MulM3x3V3(&view_inverse, &moved);
    view_inverse.m[12] = moved.x;
    view_inverse.m[13] = moved.y;
    view_inverse.m[14] = moved.z;
    view_inverse.m[15] = FIXED(1);
    FillFrustrum(planes);
    return 0;
}

void CCamera::CalculateFrustrumCornersDirections(PVector3 *corners)
{
    PMatrix3D matrix;
    PVector3 side;
    fixed vertical = FixMul(half_angle_x, aspect);
    matrix.SetupRotate(half_angle_x, up.x, up.y, up.z);
    PMatrix3D_RotatePoint(&matrix, &side, &forward);
    matrix.SetupRotate(vertical, right.x, right.y, right.z);
    PMatrix3D_RotatePoint(&matrix, &corners[0], &side);
    matrix.SetupRotate(-vertical, right.x, right.y, right.z);
    PMatrix3D_RotatePoint(&matrix, &corners[1], &side);
    matrix.SetupRotate(-half_angle_x, up.x, up.y, up.z);
    PMatrix3D_RotatePoint(&matrix, &side, &forward);
    matrix.SetupRotate(vertical, right.x, right.y, right.z);
    PMatrix3D_RotatePoint(&matrix, &corners[2], &side);
    matrix.SetupRotate(-vertical, right.x, right.y, right.z);
    PMatrix3D_RotatePoint(&matrix, &corners[3], &side);
}

static inline __attribute__((always_inline)) void Extend(PAABB3 &box, const PVector3 &by)
{
    if (by.x > box.max.x)
        box.max.x = by.x;
    else if (by.x < box.min.x)
        box.min.x = by.x;
    if (by.z > box.max.z)
        box.max.z = by.z;
    else if (by.z < box.min.z)
        box.min.z = by.z;
}

// The view on the plane clamp_height. The boxes for height 0 come out the same: GetRayIntersectWithHXOZ does not use its height.
void CCamera::CalculateCameraProiectionOnTerrain()
{
    PVector3 directions[4];
    CalculateFrustrumCornersDirections(directions);
    GetRayIntersectWithHXOZ(&view_box.min, eye, directions[0], clamp_height);
    corners[0] = view_box.max = view_box.min;
    GetRayIntersectWithHXOZ(&ground_box.min, eye, directions[0], 0);
    ground_box.max = ground_box.min;
    for (s32 i = 1; i < 4; i++) {
        PVector3 at;
        GetRayIntersectWithHXOZ(&at, eye, directions[i], clamp_height);
        corners[i] = at;
        Extend(view_box, at);
        GetRayIntersectWithHXOZ(&at, eye, directions[i], 0);
        Extend(ground_box, at);
    }
}

// keeps the view inside the part of the map that is played on
void CCamera::ClampCamera()
{
    Terrain *terrain = CSceneManager::GetInstance()->world->terrain;
    CalculateCameraProiectionOnTerrain();
#define X0 IntToFix(terrain->play_x0)
#define Z0 IntToFix(terrain->play_z0)
#define X1 IntToFix(terrain->play_x1)
#define Z1 IntToFix(terrain->play_z1)
    fixed x0 = X0, z0 = Z0, x1 = X1, z1 = Z1;
    fixed w = view_box.max.x - view_box.min.x, h = view_box.max.z - view_box.min.z;
    if (w >= x1 - x0 || h >= z1 - z0)
        return;
    { fixed dx = 0, dz = 0;
    if (view_box.min.x < X0)
        dx = view_box.min.x - X0;
    else if (view_box.max.x > X1)
        dx = view_box.max.x - X1;
    if (view_box.min.z < Z0)
        dz = view_box.min.z - Z0;
    else if (view_box.max.z > Z1)
        dz = view_box.max.z - Z1;
    if (dx || dz) {
        eye.x -= dx;
        eye.z -= dz;
        view_box.min.x -= dx;
        view_box.max.x -= dx;
        view_box.min.z -= dz;
        view_box.max.z -= dz;
        for (s32 i = 0; i < 4; i++) {
            corners[i].x -= dx;
            corners[i].z -= dz;
        }
        dirty = true;
    }
    }
}

void CCamera::Update(s32 ms)
{
    if (g_RedAlert3->screen == 3)
        return;
    height_delta = 0;
    CKeyController *keys = CKeyController_GetInstance();
    dragged = false;
    switch (mode) {
    case CAMERA_FREE:
        if (g_Hud->mode != HUD_MODE_5 && g_Hud->mode != HUD_MODE_8) {
            if (keys->time & 4)
                PanAlongForward(FixMul(g_ScriptCameraSpeed << 16, g_FrameDtSeconds));
            if (keys->time & 8)
                PanAlongForward(FixMul(-(g_ScriptCameraSpeed << 16), g_FrameDtSeconds));
            if (keys->time & 0x200000)
                Zoom(FixMul(g_ScriptCameraSpeed << 16, g_FrameDtSeconds));
            if (keys->time & 0x80000)
                Zoom(FixMul(-(g_ScriptCameraSpeed << 16), g_FrameDtSeconds));
            if (keys->time & 1)
                PanAlongRight(FixMul(g_ScriptCameraSpeed << 16, g_FrameDtSeconds));
            if (keys->time & 2)
                PanAlongRight(FixMul(-(g_ScriptCameraSpeed << 16), g_FrameDtSeconds));
            if (keys->time & 0x40000)
                Yaw(FIXED(-2.5));
            if (keys->time & 0x10000)
                Yaw(FIXED(2.5));
            if (keys->time & 0x4000)
                Pitch(FIXED(2.5));
            if (keys->time & 0x100000)
                Pitch(FIXED(-2.5));
        }
        break;
    case CAMERA_JUMP:
        mode = CAMERA_FREE;
        break;
    case CAMERA_FOLLOW:
        UpdateFollowEntity();
    case CAMERA_MOVE:
        CameraMove();
        break;
    case CAMERA_FOLLOW_KEEP:
        UpdateFollowEntity2();
        break;
    case CAMERA_ZOOM:
        UpdateCameraZooming();
        break;
    }
    UpdatePos(ms);
    UpdateHeight();
    if (mode == CAMERA_FREE)
        ClampCamera();
}
