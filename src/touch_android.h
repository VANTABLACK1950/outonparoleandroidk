#ifndef TOUCH_ANDROID_H
#define TOUCH_ANDROID_H

#include "game.h"
#include <math.h>

typedef struct {
    int id;
    Vector2 pos;
    Vector2 prev;
    bool active;
} TouchSlot;

enum {
    T_NONE = 0,
    T_STICK,
    T_CAM,
    T_BTN
};

typedef struct {
    const char *label;
    float nx, ny;   // normalized screen center (0..1)
    float r_frac;   // radius as fraction of min(w, h)
    uint16_t btn;
    int drive_axis; // 0=none, +1=gas, -1=brake
    int mode_mask;  // 1=foot, 2=drive, 3=both
} TouchBtn;

static const TouchBtn TOUCH_BTNS[] = {
    // On-foot buttons
    {"FIRE",   0.88f, 0.72f, 0.095f, BTN_FIRE,      0, 1},
    {"AIM",    0.75f, 0.78f, 0.068f, BTN_AIM,       0, 1},
    {"JUMP",   0.90f, 0.48f, 0.068f, BTN_JUMP,      0, 1},
    {"RUN",    0.77f, 0.56f, 0.062f, BTN_SPRINT,    0, 1},
    {"RELOAD", 0.65f, 0.84f, 0.055f, BTN_RELOAD,    0, 1},
    {"WEAP",   0.65f, 0.66f, 0.055f, BTN_NEXT,      0, 1},

    // Driving buttons
    {"GAS",    0.89f, 0.73f, 0.095f, 0,             1, 2},
    {"BRAKE",  0.75f, 0.78f, 0.072f, 0,            -1, 2},
    {"HORN",   0.90f, 0.48f, 0.062f, BTN_HORN,      0, 2},
    {"LIGHT",  0.77f, 0.56f, 0.058f, BTN_HEADLIGHT, 0, 2},
    {"RADIO",  0.65f, 0.84f, 0.055f, BTN_RADIO,     0, 2},

    // Shared buttons
    {"CAR",    0.89f, 0.28f, 0.062f, BTN_ENTER,     0, 3},
    {"PAUSE",  0.94f, 0.08f, 0.048f, BTN_PAUSE,     0, 3},
    {"MAP",    0.84f, 0.08f, 0.048f, BTN_MAP,       0, 3},
    {"CAM",    0.74f, 0.08f, 0.048f, BTN_CAM,       0, 3},
    {"GAR",    0.64f, 0.08f, 0.048f, BTN_GARAGE,    0, 3},
};

#define MAX_TOUCH_SLOTS 10
static struct {
    int id[MAX_TOUCH_SLOTS];
    int role[MAX_TOUCH_SLOTS];
    int btn_idx[MAX_TOUCH_SLOTS];
    Vector2 start[MAX_TOUCH_SLOTS];
    Vector2 cur[MAX_TOUCH_SLOTS];
    Vector2 prev[MAX_TOUCH_SLOTS];
    bool used[MAX_TOUCH_SLOTS];
} ts;

static int touch_find_slot(int id) {
    for (int i = 0; i < MAX_TOUCH_SLOTS; i++)
        if (ts.used[i] && ts.id[i] == id) return i;
    return -1;
}

static void touch_update_and_apply(Input *in, uint16_t *held, bool driving) {
    int w = GetScreenWidth();
    int h = GetScreenHeight();
    float mdim = (float)(w < h ? w : h);
    int mask = driving ? 2 : 1;
    int nbtns = (int)(sizeof(TOUCH_BTNS) / sizeof(TOUCH_BTNS[0]));

    int count = GetTouchPointCount();
    if (count > MAX_TOUCH_SLOTS) count = MAX_TOUCH_SLOTS;

    bool seen[MAX_TOUCH_SLOTS] = {0};
    for (int i = 0; i < count; i++) {
        int id = GetTouchPointId(i);
        Vector2 p = GetTouchPosition(i);
        int s = touch_find_slot(id);
        if (s < 0) {
            for (int k = 0; k < MAX_TOUCH_SLOTS; k++) {
                if (!ts.used[k]) { s = k; break; }
            }
            if (s < 0) continue;
            ts.used[s] = true;
            ts.id[s] = id;
            ts.start[s] = p;
            ts.cur[s] = p;
            ts.prev[s] = p;
            ts.role[s] = T_NONE;
            ts.btn_idx[s] = -1;

            // Check buttons first
            for (int b = 0; b < nbtns; b++) {
                if (!(TOUCH_BTNS[b].mode_mask & mask)) continue;
                Vector2 c = { TOUCH_BTNS[b].nx * w, TOUCH_BTNS[b].ny * h };
                float r = TOUCH_BTNS[b].r_frac * mdim * 1.15f;
                if (Vector2Distance(p, c) <= r) {
                    ts.role[s] = T_BTN;
                    ts.btn_idx[s] = b;
                    break;
                }
            }
            if (ts.role[s] == T_NONE) {
                bool stick_busy = false;
                for (int k = 0; k < MAX_TOUCH_SLOTS; k++)
                    if (ts.used[k] && k != s && ts.role[k] == T_STICK) stick_busy = true;
                if (!stick_busy && p.x < w * 0.45f && p.y > h * 0.25f) {
                    ts.role[s] = T_STICK;
                } else {
                    ts.role[s] = T_CAM;
                }
            }
        } else {
            ts.prev[s] = ts.cur[s];
            ts.cur[s] = p;
        }
        seen[s] = true;
    }

    for (int k = 0; k < MAX_TOUCH_SLOTS; k++) {
        if (ts.used[k] && !seen[k]) {
            ts.used[k] = false;
            ts.role[k] = T_NONE;
            ts.btn_idx[k] = -1;
        }
    }

    float stick_r = mdim * 0.14f;
    for (int k = 0; k < MAX_TOUCH_SLOTS; k++) {
        if (!ts.used[k]) continue;
        if (ts.role[k] == T_STICK) {
            Vector2 d = { ts.cur[k].x - ts.start[k].x, ts.cur[k].y - ts.start[k].y };
            float len = Vector2Length(d);
            if (len > stick_r) {
                d.x = d.x / len * stick_r;
                d.y = d.y / len * stick_r;
            }
            float nx = d.x / stick_r;
            float ny = -d.y / stick_r;
            if (fabsf(nx) > 0.12f) in->mx = nx;
            if (fabsf(ny) > 0.12f) in->my = ny;
        } else if (ts.role[k] == T_CAM) {
            Vector2 md = { ts.cur[k].x - ts.prev[k].x, ts.cur[k].y - ts.prev[k].y };
            in->lx += md.x * 0.0045f;
            in->ly += md.y * 0.0040f;
        } else if (ts.role[k] == T_BTN && ts.btn_idx[k] >= 0) {
            const TouchBtn *b = &TOUCH_BTNS[ts.btn_idx[k]];
            if (b->btn) *held |= b->btn;
            if (b->drive_axis > 0) in->my = 1.0f;
            if (b->drive_axis < 0) in->my = -1.0f;
        }
    }
}

static void touch_draw_overlay(int w, int h, bool driving) {
    float mdim = (float)(w < h ? w : h);
    int mask = driving ? 2 : 1;
    int nbtns = (int)(sizeof(TOUCH_BTNS) / sizeof(TOUCH_BTNS[0]));

    // Draw virtual stick base (bottom-left hint or active stick)
    Vector2 stick_center = { w * 0.16f, h * 0.72f };
    Vector2 knob = stick_center;
    float stick_r = mdim * 0.14f;
    for (int k = 0; k < MAX_TOUCH_SLOTS; k++) {
        if (ts.used[k] && ts.role[k] == T_STICK) {
            stick_center = ts.start[k];
            Vector2 d = { ts.cur[k].x - ts.start[k].x, ts.cur[k].y - ts.start[k].y };
            float len = Vector2Length(d);
            if (len > stick_r) { d.x = d.x / len * stick_r; d.y = d.y / len * stick_r; }
            knob = (Vector2){ stick_center.x + d.x, stick_center.y + d.y };
            break;
        }
    }
    DrawCircleLines((int)stick_center.x, (int)stick_center.y, stick_r, (Color){255, 255, 255, 110});
    DrawCircleV(stick_center, stick_r, (Color){255, 255, 255, 24});
    DrawCircleV(knob, stick_r * 0.38f, (Color){255, 255, 255, 130});

    // Draw buttons
    int font_sz = (int)(mdim * 0.026f);
    if (font_sz < 12) font_sz = 12;
    for (int b = 0; b < nbtns; b++) {
        if (!(TOUCH_BTNS[b].mode_mask & mask)) continue;
        bool active = false;
        for (int k = 0; k < MAX_TOUCH_SLOTS; k++)
            if (ts.used[k] && ts.role[k] == T_BTN && ts.btn_idx[k] == b) active = true;

        Vector2 c = { TOUCH_BTNS[b].nx * w, TOUCH_BTNS[b].ny * h };
        float r = TOUCH_BTNS[b].r_frac * mdim;
        DrawCircleV(c, r, active ? (Color){255, 200, 60, 140} : (Color){20, 24, 30, 115});
        DrawCircleLines((int)c.x, (int)c.y, r, active ? (Color){255, 220, 100, 230} : (Color){255, 255, 255, 125});
        int tw = MeasureText(TOUCH_BTNS[b].label, font_sz);
        DrawText(TOUCH_BTNS[b].label, (int)(c.x - tw * 0.5f), (int)(c.y - font_sz * 0.5f), font_sz, (Color){255, 255, 255, 220});
    }
}

#endif
