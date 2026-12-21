// The compositor's shaders: melonDS's GL compositor (GPU_OpenGL_shaders.h) and EXPAND's margins (pk_nds_wide.cpp's
// composed()) in one. Shared by the app (pk_nds_gl.cpp, OpenGL ES 3.0) and the desktop host (linux/melonds/
// core_melonds.cpp, OpenGL 3.2's GLSL 1.50): each puts its own #version line (and the app its precisions) first.
#pragma once

static const char* const PK_NDS_GL_VS = R"(
in vec2 aPos;
uniform vec4 uWin;   // the window in DS pixels: x, y, w, h
uniform int uFlip;   // 1: the window's row 0 at the image's top (the SurfaceTexture), 0: at the target's row 0 (a readback)
out vec2 vDs;
void main()
{
    float fy = uFlip != 0 ? 0.5 - 0.5 * aPos.y : 0.5 + 0.5 * aPos.y;
    vDs = vec2(uWin.x + (0.5 + 0.5 * aPos.x) * uWin.z, uWin.y + fy * uWin.w);
    gl_Position = vec4(aPos, 0.0, 1.0);
}
)";

static const char* const PK_NDS_GL_FS = R"(
uniform usampler2D uScreen;   // both screens' 2D lines, melonDS's accelerated layout: 3 x 256 + 1 words a line
uniform sampler2D u3D;        // the frame's 3D (B, G, R, A, as melonDS's renderer writes it)
uniform ivec4 u3DView;        // the screen's (0, 0) at (x, y) in it, w x h DS pixels
uniform int u3DScale;
uniform sampler2D uPlan;      // EXPAND's margins: colour, and what to do there in alpha (PK_NDS_PLAN_*)
uniform ivec4 uPlanRect;      // what it covers: x, y, w, h in DS pixels (w 0: no margins)
uniform int uBoth;            // 1: both screens, rows 0-383 (the 1x copy); 0: the top screen and its margins
uniform ivec3 uBackdrop;      // the margins' compose: the backdrop (6 bits a channel), BLDCNT, EVA, EVB, brightness
uniform ivec4 uBlend;
uniform ivec2 uFx;            // BLDCNT's brightness up / down where nothing's over the 3D: mode << 14 | EVY, its targets

in vec2 vDs;
out vec4 oColor;

ivec4 Fetch3D(vec2 p)
{
    ivec2 c = ivec2(floor((p + vec2(u3DView.xy)) * float(u3DScale)));
    if (any(lessThan(c, ivec2(0))) || any(greaterThanEqual(c, u3DView.zw * u3DScale))) return ivec4(0);
    return ivec4(texelFetch(u3D, c, 0).bgra * vec4(63.0, 63.0, 63.0, 31.0));
}

ivec4 Brightness(ivec4 pixel, int mode, int evy)
{
    evy = min(evy, 16);
    if (mode == 1) pixel += ((0x3F - pixel) * evy) >> 4;
    else if (mode == 2) pixel -= ((pixel * evy) + 0xF) >> 4;
    return pixel;
}

// melonDS's compositor for screen pixel [ip] (its row [rowBase] + y in uScreen), the 3D read at [p].
ivec4 Screen(ivec2 ip, vec2 p, int rowBase)
{
    ivec4 pixel = ivec4(texelFetch(uScreen, ivec2(ip.x, ip.y + rowBase), 0));
    ivec4 mbright = ivec4(texelFetch(uScreen, ivec2(768, ip.y + rowBase), 0));
    int dispmode = mbright.b & 0x3;
    // mbright.a == HOFS bit0..7, mbright.b bit7 == HOFS bit8 (sign)
    float xoff = float(mbright.a - ((mbright.b & 0x80) * 2));

    if (dispmode == 1)
    {
        ivec4 val1 = pixel;
        ivec4 val2 = ivec4(texelFetch(uScreen, ivec2(ip.x + 256, ip.y + rowBase), 0));
        ivec4 val3 = ivec4(texelFetch(uScreen, ivec2(ip.x + 512, ip.y + rowBase), 0));
        int compmode = val3.a & 0xF;
        ivec4 _3dpix = compmode <= 4 ? Fetch3D(vec2(p.x + xoff, p.y)) : ivec4(0);

        if (compmode == 4)
        {
            // 3D on top, blending
            if (_3dpix.a > 0)
            {
                int eva = (_3dpix.a & 0x1F) + 1;
                int evb = 32 - eva;
                val1 = min(((_3dpix * eva) + (val1 * evb) + 0x10) >> 5, 0x3F);
            }
            else
                val1 = val2;
        }
        else if (compmode == 1)
        {
            // 3D on bottom, blending
            if (_3dpix.a > 0)
                val1 = min(((val1 * val3.g) + (_3dpix * val3.b) + 0x8) >> 4, 0x3F);
            else
                val1 = val2;
        }
        else if (compmode <= 3)
        {
            // 3D on top, normal / fade
            if (_3dpix.a > 0)
            {
                int evy = val3.g;
                val1 = _3dpix;
                if (compmode == 2) val1 += (((0x3F - val1) * evy) + 0x8) >> 4;
                else if (compmode == 3) val1 -= ((val1 * evy) + 0x7) >> 4;
            }
            else
                val1 = val2;
        }
        pixel = val1;
    }

    if (dispmode != 0) pixel = Brightness(pixel, mbright.g >> 6, mbright.r & 0x1F);
    return pixel;
}

vec4 Out(ivec3 c)
{
    c = (c << 2) | (c >> 4);
    return vec4(vec3(c) / 255.0, 1.0);
}

// A margin pixel by EXPAND's plan: pk_nds_wide.cpp's composed() - the 3D under the 2D blended over it, else the 3D's
// alpha against the backdrop - or a battle's 3D over its background, then the master brightness.
vec4 Margin(ivec2 ip, vec2 p)
{
    ivec2 q = ip - uPlanRect.xy;
    if (any(lessThan(q, ivec2(0))) || any(greaterThanEqual(q, uPlanRect.zw))) return vec4(0.0, 0.0, 0.0, 1.0);
    ivec4 plan = ivec4(texelFetch(uPlan, q, 0) * 255.0 + 0.5);
    if (plan.a == 0) return vec4(vec3(plan.rgb) / 255.0, 1.0);
    if (plan.a == 3)
    {
        ivec2 s = ivec2(plan.r | (plan.b << 8), plan.g);
        return Out(Screen(s, vec2(s) + 0.5, 0).rgb);
    }
    ivec4 c3 = Fetch3D(p);
    bool has3D = c3.a > 0;
    int blendCnt = uBlend.x;
    if (plan.a == 4)
    {
        // A battle: its 3D over the background, or a sprite (PK_NDS_PLAN_UNDER_OBJ)
        ivec3 c = plan.rgb & 0x3F;
        if (has3D)
        {
            int eva = (c3.a & 0x1F) + 1;
            bool target2 = (blendCnt & ((plan.r & 0x80) != 0 ? 0x1000 : 0x800)) != 0;
            c = target2 && eva < 32 ? min((c3.rgb * eva + c * (32 - eva) + 0x10) >> 5, ivec3(0x3F)) : c3.rgb;
        }
        return Out(Brightness(ivec4(c, 0), uBlend.w >> 14, uBlend.w & 0x1F).rgb);
    }
    ivec3 under = has3D ? c3.rgb : uBackdrop;
    ivec3 c = under;
    if (plan.a == 2)
    {
        bool target2 = (blendCnt & (has3D ? 0x100 : 0x2000)) != 0;
        c = target2 ? min((plan.rgb * uBlend.y + under * uBlend.z + 8) >> 4, ivec3(0x3F)) : plan.rgb;
    }
    else if (has3D && (blendCnt & 0x2000) != 0)
    {
        int eva = (c3.a & 0x1F) + 1;
        if (eva < 32) c = min((c3.rgb * eva + uBackdrop * (32 - eva) + 0x10) >> 5, ivec3(0x3F));
    }
    if (plan.a != 2 && (uFx.y & (has3D ? 1 : 0x20)) != 0)
    {
        // BLDCNT's brightness up / down (melonDS's biases: 8 up, 7 down; the master brightness's are 0 / 15).
        int evy = min(uFx.x & 0x1F, 16);
        if ((uFx.x >> 14) == 1) c += ((0x3F - c) * evy + 8) >> 4;
        else if ((uFx.x >> 14) == 2) c -= (c * evy + 7) >> 4;
    }
    c = Brightness(ivec4(c, 0), uBlend.w >> 14, uBlend.w & 0x1F).rgb;
    return Out(c);
}

void main()
{
    ivec2 ip = ivec2(floor(vDs));
    if (uBoth != 0)
    {
        int screen = ip.y >= 192 ? 1 : 0;
        ivec2 sp = ivec2(ip.x, ip.y - 192 * screen);
        oColor = Out(Screen(sp, vec2(vDs.x, vDs.y - 192.0 * float(screen)), 192 * screen).rgb);
        return;
    }
    if (ip.x >= 0 && ip.x < 256 && ip.y >= 0 && ip.y < 192)
        oColor = Out(Screen(ip, vDs, 0).rgb);
    else
        oColor = Margin(ip, vDs);
}
)";
