/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2026 TheSuperHackers
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

// TheSuperHackers @refactor bobtista 08/10/2026 DX8 definition of the Renderer
// methods. Init and Shutdown own the DX8Wrapper lifecycle. Most rendering methods
// are one-line trampolines to the existing DX8Wrapper static API. The effect
// passes set the DX8 states of their effect.

#include "WW3D2/Renderer.h"

#include "WW3D2/dx8wrapper.h"
#include "WW3D2/formconv.h"
#include "WWMath/vector3.h"
#include "WW3D2/lightenvironment.h"
#include "WW3D2/shader.h"
#include "WW3D2/vertmaterial.h"
#include "WWDebug/wwdebug.h"
#include "Lib/BaseType.h"

#include <d3dx8math.h>

static D3DTRANSFORMSTATETYPE To_D3D_Transform(RenderTransform transform)
{
    switch (transform)
    {
    case RenderTransform_World:
        return D3DTS_WORLD;
    case RenderTransform_View:
        return D3DTS_VIEW;
    case RenderTransform_Projection:
        return D3DTS_PROJECTION;
    }
    WWASSERT(0);
    return D3DTS_WORLD;
}

static D3DFILLMODE To_D3D_Fill_Mode(RenderFillMode mode)
{
    switch (mode)
    {
    case RenderFillMode_Point:
        return D3DFILL_POINT;
    case RenderFillMode_Wireframe:
        return D3DFILL_WIREFRAME;
    case RenderFillMode_Solid:
        return D3DFILL_SOLID;
    }
    WWASSERT(0);
    return D3DFILL_SOLID;
}

static unsigned int To_D3D_Color_Write_Mask(RenderColorWriteMask mask)
{
    WWASSERT((mask & ~(RenderColorWrite_RGB | RenderColorWrite_Alpha)) == 0);
    unsigned int d3dMask = 0;
    if (mask & RenderColorWrite_Red)
    {
        d3dMask |= D3DCOLORWRITEENABLE_RED;
    }
    if (mask & RenderColorWrite_Green)
    {
        d3dMask |= D3DCOLORWRITEENABLE_GREEN;
    }
    if (mask & RenderColorWrite_Blue)
    {
        d3dMask |= D3DCOLORWRITEENABLE_BLUE;
    }
    if (mask & RenderColorWrite_Alpha)
    {
        d3dMask |= D3DCOLORWRITEENABLE_ALPHA;
    }
    return d3dMask;
}

static D3DBLEND To_D3D_Blend(RenderBlend blend)
{
    switch (blend)
    {
    case RenderBlend_Zero:
        return D3DBLEND_ZERO;
    case RenderBlend_One:
        return D3DBLEND_ONE;
    case RenderBlend_SrcColor:
        return D3DBLEND_SRCCOLOR;
    case RenderBlend_InvSrcColor:
        return D3DBLEND_INVSRCCOLOR;
    case RenderBlend_SrcAlpha:
        return D3DBLEND_SRCALPHA;
    case RenderBlend_InvSrcAlpha:
        return D3DBLEND_INVSRCALPHA;
    case RenderBlend_DestAlpha:
        return D3DBLEND_DESTALPHA;
    case RenderBlend_InvDestAlpha:
        return D3DBLEND_INVDESTALPHA;
    case RenderBlend_DestColor:
        return D3DBLEND_DESTCOLOR;
    case RenderBlend_InvDestColor:
        return D3DBLEND_INVDESTCOLOR;
    case RenderBlend_SrcAlphaSat:
        return D3DBLEND_SRCALPHASAT;
    }
    WWASSERT(0);
    return D3DBLEND_ONE;
}

static D3DBLENDOP To_D3D_Blend_Op(RenderBlendOp op)
{
    switch (op)
    {
    case RenderBlendOp_Add:
        return D3DBLENDOP_ADD;
    case RenderBlendOp_Subtract:
        return D3DBLENDOP_SUBTRACT;
    case RenderBlendOp_RevSubtract:
        return D3DBLENDOP_REVSUBTRACT;
    case RenderBlendOp_Min:
        return D3DBLENDOP_MIN;
    case RenderBlendOp_Max:
        return D3DBLENDOP_MAX;
    }
    WWASSERT(0);
    return D3DBLENDOP_ADD;
}

static bool Initialized = false;
static bool Lite = false;

bool Renderer::Init(void * window, bool lite)
{
    WWASSERT(!Initialized);
    if (Initialized)
    {
        return true;
    }

    Init_D3D_To_WW3_Conversion();
    WWDEBUG_SAY(("Init DX8Wrapper"));
    if (!DX8Wrapper::Init(window, lite))
    {
        return false;
    }

    Initialized = true;
    Lite = lite;
    return true;
}

void Renderer::Shutdown()
{
    if (Initialized && !Lite)
    {
        DX8Wrapper::Shutdown();
    }
    Initialized = false;
}

int Renderer::Get_Render_Device_Count()
{
    return DX8Wrapper::Get_Render_Device_Count();
}

int Renderer::Get_Render_Device()
{
    return DX8Wrapper::Get_Render_Device();
}

const char * Renderer::Get_Render_Device_Name(int device_index)
{
    return DX8Wrapper::Get_Render_Device_Name(device_index);
}

void Renderer::Get_Device_Resolution(int & width, int & height, int & bits, bool & windowed)
{
    DX8Wrapper::Get_Device_Resolution(width, height, bits, windowed);
}

void Renderer::Get_Render_Target_Resolution(int & width, int & height, int & bits, bool & windowed)
{
    DX8Wrapper::Get_Render_Target_Resolution(width, height, bits, windowed);
}

int Renderer::Get_Device_Resolution_Width()
{
    return DX8Wrapper::Get_Device_Resolution_Width();
}

int Renderer::Get_Device_Resolution_Height()
{
    return DX8Wrapper::Get_Device_Resolution_Height();
}

bool Renderer::Is_Windowed()
{
    return DX8Wrapper::Is_Windowed();
}

int Renderer::Get_Texture_Bitdepth()
{
    return DX8Wrapper::Get_Texture_Bitdepth();
}

int Renderer::Get_Swap_Interval()
{
    return DX8Wrapper::Get_Swap_Interval();
}

bool Renderer::Has_Stencil()
{
    return DX8Wrapper::Has_Stencil();
}

WW3DFormat Renderer::Get_Back_Buffer_Format()
{
    return DX8Wrapper::getBackBufferFormat();
}

bool Renderer::Supports_Texture_Format(WW3DFormat format)
{
    return DX8Wrapper::Get_Current_Caps()->Support_Texture_Format(format);
}

bool Renderer::Supports_DXTC()
{
    return DX8Wrapper::Get_Current_Caps()->Support_DXTC();
}

bool Renderer::Supports_Dot3()
{
    return DX8Wrapper::Get_Current_Caps()->Support_Dot3();
}

bool Renderer::Supports_Point_Sprites()
{
    return DX8Wrapper::Get_Current_Caps()->Support_PointSprites();
}

bool Renderer::Supports_NPatches()
{
    return DX8Wrapper::Get_Current_Caps()->Support_NPatches();
}

bool Renderer::Supports_Bump_Envmap()
{
    return DX8Wrapper::Get_Current_Caps()->Support_Bump_Envmap();
}

bool Renderer::Supports_Bump_Envmap_Luminance()
{
    return DX8Wrapper::Get_Current_Caps()->Support_Bump_Envmap_Luminance();
}

bool Renderer::Supports_ZBias()
{
    return DX8Wrapper::Get_Current_Caps()->Support_ZBias();
}

int Renderer::Get_Max_Textures_Per_Pass()
{
    return DX8Wrapper::Get_Current_Caps()->Get_Max_Textures_Per_Pass();
}

void Renderer::Set_Gamma(float gamma, float bright, float contrast, bool calibrate, bool uselimit)
{
    DX8Wrapper::Set_Gamma(gamma, bright, contrast, calibrate, uselimit);
}

void Renderer::Begin_Scene()
{
    DX8Wrapper::Begin_Scene();
}

void Renderer::End_Scene(bool flip_frame)
{
    DX8Wrapper::End_Scene(flip_frame);
}

void Renderer::Flip_To_Primary()
{
    DX8Wrapper::Flip_To_Primary();
}

void Renderer::Clear(bool clear_color, bool clear_z_stencil,
                     const Vector3 & color,
                     float dest_alpha, float z, unsigned int stencil)
{
    DX8Wrapper::Clear(clear_color, clear_z_stencil, color, dest_alpha, z, stencil);
}

void Renderer::Set_Viewport(const RenderViewport & viewport)
{
    D3DVIEWPORT8 vp;
    vp.X      = viewport.x;
    vp.Y      = viewport.y;
    vp.Width  = viewport.width;
    vp.Height = viewport.height;
    vp.MinZ   = viewport.min_z;
    vp.MaxZ   = viewport.max_z;
    DX8Wrapper::Set_Viewport(&vp);
}

void Renderer::Invalidate_Cached_Render_States()
{
    DX8Wrapper::Invalidate_Cached_Render_States();
}

void Renderer::Set_Render_Target_With_Z(TextureClass * texture, ZTextureClass * ztexture)
{
    DX8Wrapper::Set_Render_Target_With_Z(texture, ztexture);
}

void Renderer::Set_Default_Render_Target()
{
    DX8Wrapper::Set_Render_Target(static_cast<IDirect3DSurface8 *>(nullptr));
}

bool Renderer::Is_Render_To_Texture()
{
    return DX8Wrapper::Is_Render_To_Texture();
}

void Renderer::Set_Shader(const ShaderClass & shader)
{
    DX8Wrapper::Set_Shader(shader);
}

void Renderer::Set_Material(const VertexMaterialClass * material)
{
    DX8Wrapper::Set_Material(material);
}

void Renderer::Set_Texture(unsigned stage, TextureBaseClass * texture)
{
    DX8Wrapper::Set_Texture(stage, texture);
}

void Renderer::Apply_Render_State_Changes()
{
    DX8Wrapper::Apply_Render_State_Changes();
}

void Renderer::Set_Fill_Mode(RenderFillMode mode)
{
    DX8Wrapper::Set_DX8_Render_State(D3DRS_FILLMODE, To_D3D_Fill_Mode(mode));
}

void Renderer::Set_Color_Write_Mask(RenderColorWriteMask mask)
{
    DX8Wrapper::Set_DX8_Render_State(D3DRS_COLORWRITEENABLE, To_D3D_Color_Write_Mask(mask));
}

void Renderer::Set_Alpha_Blend_Enable(bool enable)
{
    DX8Wrapper::Set_DX8_Render_State(D3DRS_ALPHABLENDENABLE, enable ? TRUE : FALSE);
}

void Renderer::Set_Blend_Factors(RenderBlend src, RenderBlend dest)
{
    DX8Wrapper::Set_DX8_Render_State(D3DRS_SRCBLEND, To_D3D_Blend(src));
    DX8Wrapper::Set_DX8_Render_State(D3DRS_DESTBLEND, To_D3D_Blend(dest));
}

void Renderer::Set_Blend_Op(RenderBlendOp op)
{
    DX8Wrapper::Set_DX8_Render_State(D3DRS_BLENDOP, To_D3D_Blend_Op(op));
}

void Renderer::Set_Vertex_Buffer(const VertexBufferClass * vb, unsigned stream)
{
    DX8Wrapper::Set_Vertex_Buffer(vb, stream);
}

void Renderer::Set_Vertex_Buffer(const DynamicVBAccessClass & vba)
{
    DX8Wrapper::Set_Vertex_Buffer(vba);
}

void Renderer::Set_Index_Buffer(const IndexBufferClass * ib, unsigned int index_base_offset)
{
    DX8Wrapper::Set_Index_Buffer(ib, check_cast<unsigned short>(index_base_offset));
}

void Renderer::Set_Index_Buffer(const DynamicIBAccessClass & iba, unsigned int index_base_offset)
{
    DX8Wrapper::Set_Index_Buffer(iba, check_cast<unsigned short>(index_base_offset));
}

void Renderer::Set_Index_Buffer_Index_Offset(unsigned offset)
{
    DX8Wrapper::Set_Index_Buffer_Index_Offset(offset);
}

void Renderer::Draw_Triangles(unsigned int buffer_type, unsigned int start_index, unsigned int polygon_count,
                              unsigned int min_vertex_index, unsigned int vertex_count)
{
    DX8Wrapper::Draw_Triangles(buffer_type, check_cast<unsigned short>(start_index), check_cast<unsigned short>(polygon_count),
                               check_cast<unsigned short>(min_vertex_index), check_cast<unsigned short>(vertex_count));
}

void Renderer::Draw_Triangles(unsigned int start_index, unsigned int polygon_count,
                              unsigned int min_vertex_index, unsigned int vertex_count)
{
    DX8Wrapper::Draw_Triangles(check_cast<unsigned short>(start_index), check_cast<unsigned short>(polygon_count),
                               check_cast<unsigned short>(min_vertex_index), check_cast<unsigned short>(vertex_count));
}

void Renderer::Draw_Strip(unsigned int start_index, unsigned int polygon_count,
                          unsigned int min_vertex_index, unsigned int vertex_count)
{
    DX8Wrapper::Draw_Strip(check_cast<unsigned short>(start_index), check_cast<unsigned short>(polygon_count),
                           check_cast<unsigned short>(min_vertex_index), check_cast<unsigned short>(vertex_count));
}

void Renderer::Set_Transform(RenderTransform transform, const Matrix4x4 & m)
{
    DX8Wrapper::Set_Transform(To_D3D_Transform(transform), m);
}

void Renderer::Set_Transform(RenderTransform transform, const Matrix3D & m)
{
    DX8Wrapper::Set_Transform(To_D3D_Transform(transform), m);
}

void Renderer::Set_Texture_Transform(unsigned stage, const Matrix4x4 & m)
{
    WWASSERT(stage < MAX_TEXTURE_STAGES);
    DX8Wrapper::Set_Transform(static_cast<D3DTRANSFORMSTATETYPE>(D3DTS_TEXTURE0 + stage), m);
}

void Renderer::Get_Transform(RenderTransform transform, Matrix4x4 & m)
{
    DX8Wrapper::Get_Transform(To_D3D_Transform(transform), m);
}

void Renderer::Set_World_Identity()
{
    DX8Wrapper::Set_World_Identity();
}

void Renderer::Set_View_Identity()
{
    DX8Wrapper::Set_View_Identity();
}

void Renderer::Set_Projection_Transform_With_Z_Bias(const Matrix4x4 & matrix, float znear, float zfar)
{
    DX8Wrapper::Set_Projection_Transform_With_Z_Bias(matrix, znear, zfar);
}

void Renderer::Set_Ambient(const Vector3 & color)
{
    DX8Wrapper::Set_Ambient(color);
}

void Renderer::Set_Light_Environment(LightEnvironmentClass * light_env)
{
    DX8Wrapper::Set_Light_Environment(light_env);
}

void Renderer::Set_Light(unsigned index, const LightClass & light)
{
    DX8Wrapper::Set_Light(index, light);
}

void Renderer::Clear_Light(unsigned index)
{
    DX8Wrapper::Set_Light(index, nullptr);
}

void Renderer::Set_Fog(bool enable, const Vector3 & color, float start, float end)
{
    DX8Wrapper::Set_Fog(enable, color, start, end);
}

void Renderer::Begin_Projected_Overlay(const RenderProjectedOverlay & overlay)
{
    VertexMaterialClass * material = VertexMaterialClass::Get_Preset(VertexMaterialClass::PRELIT_DIFFUSE);
    DX8Wrapper::Set_Material(material);
    REF_PTR_RELEASE(material);
    DX8Wrapper::Set_Texture(0, overlay.texture);
    DX8Wrapper::Set_Shader(ShaderClass::_PresetMultiplicativeSpriteShader);
    DX8Wrapper::Apply_Render_State_Changes();

    DX8Wrapper::Set_DX8_Texture_Stage_State(0, D3DTSS_TEXCOORDINDEX, D3DTSS_TCI_CAMERASPACEPOSITION);
    DX8Wrapper::Set_DX8_Texture_Stage_State(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT2);
    DX8Wrapper::Set_DX8_Render_State(D3DRS_ZFUNC, D3DCMP_EQUAL);

    D3DXMATRIX view;
    DX8Wrapper::_Get_DX8_Transform(D3DTS_VIEW, view);

    D3DXMATRIX inverse_view;
    float determinant;
    D3DXMatrixInverse(&inverse_view, &determinant, &view);

    D3DXMATRIX offset;
    D3DXMATRIX scale;
    D3DXMatrixTranslation(&offset, overlay.projection.offset_x, overlay.projection.offset_y, 0);
    D3DXMatrixScaling(&scale, overlay.projection.scale_x, overlay.projection.scale_y, 1);
    const D3DXMATRIX texture = (inverse_view * offset) * scale;
    DX8Wrapper::_Set_DX8_Transform(D3DTS_TEXTURE0, texture);
}

void Renderer::End_Projected_Overlay()
{
    DX8Wrapper::Set_Texture(0, nullptr);
    DX8Wrapper::Set_DX8_Render_State(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
    DX8Wrapper::Set_DX8_Texture_Stage_State(0, D3DTSS_TEXCOORDINDEX, 0);
    DX8Wrapper::Set_DX8_Texture_Stage_State(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
}
