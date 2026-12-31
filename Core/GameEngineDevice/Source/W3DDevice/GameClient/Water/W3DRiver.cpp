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

#include "W3DDevice/GameClient/W3DRiver.h"
#include "W3DDevice/GameClient/HeightMap.h"
#include "W3DDevice/GameClient/W3DShroud.h"
#include "W3DDevice/GameClient/W3DShaderManager.h"
#include "WWLib/simplevec.h"
#include "WW3D2/assetmgr.h"
#include "WW3D2/camera.h"
#include "WW3D2/dx8wrapper.h"
#include "WW3D2/dx8vertexbuffer.h"
#include "WW3D2/dx8indexbuffer.h"
#include "WW3D2/texture.h"
#include "WW3D2/vertmaterial.h"
#include "WW3D2/Renderer.h"
#include "Common/GlobalData.h"
#include "Common/GameLOD.h"
#include "GameClient/Color.h"
#include "GameClient/Water.h"
#include "GameLogic/PolygonTrigger.h"
#include "d3dx8math.h"

#define NOISE_REPEAT_FACTOR ((float)(1.0f/(16.0f)))
#define REFLECTION_FACTOR 0.1f

static Bool wireframeForDebug = 0;

// TheSuperHackers @bugfix arcticdolphin 24/10/2026 Subdivide rivers for per-cell shroud sampling.
struct RiverMeshVertex
{
	Real x, y;
	Real weightB, weightC;
	UnsignedShort sources[3];
};

struct RiverPolygon
{
	RiverMeshVertex vertices[12];
	Int count;
};

struct RiverShroudGrid
{
	Real cellWidth, cellHeight;
	Int cellsX, cellsY;

	RiverShroudGrid(W3DShroud *shroud) : cellWidth(1), cellHeight(1), cellsX(0), cellsY(0)
	{
		if (shroud && shroud->getCellWidth() > 0 && shroud->getCellHeight() > 0 &&
			shroud->getNumShroudCellsX() > 0 && shroud->getNumShroudCellsY() > 0)
		{
			cellWidth = shroud->getCellWidth();
			cellHeight = shroud->getCellHeight();
			cellsX = shroud->getNumShroudCellsX();
			cellsY = shroud->getNumShroudCellsY();
		}
	}
};

static Int getRiverVertexDiffuse(W3DShroud *shroud, Real x, Real y, Real shadeR, Real shadeG, Real shadeB, Int diffuse)
{
	if (!shroud)
		return diffuse;

	const Real shroudScale = shroud->sampleShroudLevel(x, y) / 255.0f;
	return GameMakeColor(
		(Int)(shadeR * shroudScale),
		(Int)(shadeG * shroudScale),
		(Int)(shadeB * shroudScale),
		((diffuse >> 24) & 0xff) * shroudScale);
}

static Real getRiverCoordinate(const RiverMeshVertex &vertex, Int axis)
{
	if (axis == 0)
		return vertex.x;
	return vertex.y;
}

static void clipRiverPolygon(const RiverPolygon &input, RiverPolygon &output, Int axis, Real boundary, Bool keepGreater)
{
	output.count = 0;
	if (input.count == 0)
		return;

	RiverMeshVertex previous = input.vertices[input.count - 1];
	double previousDistance = (double)getRiverCoordinate(previous, axis) - boundary;
	if (!keepGreater)
		previousDistance = -previousDistance;
	for (Int i = 0; i < input.count; ++i)
	{
		const RiverMeshVertex &current = input.vertices[i];
		double distance = (double)getRiverCoordinate(current, axis) - boundary;
		if (!keepGreater)
			distance = -distance;
		if ((distance < 0 && previousDistance > 0) || (distance > 0 && previousDistance < 0))
		{
			const double fraction = previousDistance / (previousDistance - distance);
			RiverMeshVertex vertex = previous;
			vertex.x += ((double)current.x - previous.x) * fraction;
			vertex.y += ((double)current.y - previous.y) * fraction;
			vertex.weightB += ((double)current.weightB - previous.weightB) * fraction;
			vertex.weightC += ((double)current.weightC - previous.weightC) * fraction;
			if (axis == 0)
				vertex.x = boundary;
			else
				vertex.y = boundary;
			output.vertices[output.count++] = vertex;
		}
		if (distance >= 0)
			output.vertices[output.count++] = current;
		previous = current;
		previousDistance = distance;
	}
}

class RiverTriangleBatch
{
public:
	RiverTriangleBatch(const VertexFormatXYZNDUV2 *sources, W3DShroud *shroud, Real shadeR, Real shadeG, Real shadeB, Int diffuse) :
		m_vertices(BATCH_VERTICES), m_count(0), m_sources(sources), m_shroud(shroud),
		m_shadeR(shadeR), m_shadeG(shadeG), m_shadeB(shadeB), m_diffuse(diffuse) {}

	void addVertex(const RiverMeshVertex &meshVertex)
	{
		if (m_count == BATCH_VERTICES)
			flush();
		const VertexFormatXYZNDUV2 &a = m_sources[meshVertex.sources[0]];
		const VertexFormatXYZNDUV2 &b = m_sources[meshVertex.sources[1]];
		const VertexFormatXYZNDUV2 &c = m_sources[meshVertex.sources[2]];
		VertexFormatXYZNDUV2 vertex = a;
		vertex.x = meshVertex.x;
		vertex.y = meshVertex.y;
		vertex.z = a.z + (b.z - a.z) * meshVertex.weightB + (c.z - a.z) * meshVertex.weightC;
		vertex.u1 = a.u1 + (b.u1 - a.u1) * meshVertex.weightB + (c.u1 - a.u1) * meshVertex.weightC;
		vertex.v1 = a.v1 + (b.v1 - a.v1) * meshVertex.weightB + (c.v1 - a.v1) * meshVertex.weightC;
		vertex.u2 = a.u2 + (b.u2 - a.u2) * meshVertex.weightB + (c.u2 - a.u2) * meshVertex.weightC;
		vertex.v2 = a.v2 + (b.v2 - a.v2) * meshVertex.weightB + (c.v2 - a.v2) * meshVertex.weightC;
		// TheSuperHackers @bugfix afc-afc0 14/04/2026 Apply shroud per-vertex to avoid double-darkening
		// at river borders.
		vertex.diffuse = getRiverVertexDiffuse(m_shroud, vertex.x, vertex.y, m_shadeR, m_shadeG, m_shadeB, m_diffuse);
		m_vertices[m_count++] = vertex;
	}

	void flush()
	{
		if (m_count == 0)
			return;
		DynamicIBAccessClass ibAccess(BUFFER_TYPE_DYNAMIC_DX8, m_count);
		{
			DynamicIBAccessClass::WriteLockClass lock(&ibAccess);
			UnsignedShort *indices = lock.Get_Index_Array();
			for (Int i = 0; i < m_count; ++i)
				indices[i] = i;
		}
		DynamicVBAccessClass vbAccess(BUFFER_TYPE_DYNAMIC_DX8, dynamic_fvf_type, m_count);
		{
			DynamicVBAccessClass::WriteLockClass lock(&vbAccess);
			memcpy(lock.Get_Formatted_Vertex_Array(), &m_vertices[0], m_count * sizeof(m_vertices[0]));
		}
		Renderer::Set_Index_Buffer(ibAccess, 0);
		Renderer::Set_Vertex_Buffer(vbAccess);
		Renderer::Draw_Triangles(0, m_count / 3, 0, m_count);
		m_count = 0;
	}

private:
	enum { BATCH_VERTICES = 4095 };
	SimpleVecClass<VertexFormatXYZNDUV2> m_vertices;
	Int m_count;
	const VertexFormatXYZNDUV2 *m_sources;
	W3DShroud *m_shroud;
	Real m_shadeR, m_shadeG, m_shadeB;
	Int m_diffuse;
};

class RiverMeshBuilder
{
public:
	RiverMeshBuilder(const VertexFormatXYZNDUV2 *sources, const RiverShroudGrid &grid, RiverTriangleBatch &batch) :
		m_sources(sources), m_grid(grid), m_batch(batch) {}

	void addTriangle(Int a, Int b, Int c)
	{
		RiverPolygon polygon;
		polygon.count = 3;
		const Int indices[] = { a, b, c };
		for (Int source = 0; source < 3; ++source)
		{
			RiverMeshVertex &vertex = polygon.vertices[source];
			vertex.x = m_sources[indices[source]].x;
			vertex.y = m_sources[indices[source]].y;
			vertex.weightB = 0;
			vertex.weightC = 0;
			vertex.sources[0] = a;
			vertex.sources[1] = b;
			vertex.sources[2] = c;
		}
		polygon.vertices[1].weightB = 1;
		polygon.vertices[2].weightC = 1;
		if (m_grid.cellsX == 0 || m_grid.cellsY == 0)
		{
			addPolygon(polygon);
			return;
		}

		// No subdivision beyond the uniform shroud border.
		const Real boundaries[] =
		{
			-0.5f * m_grid.cellWidth, (m_grid.cellsX + 0.5f) * m_grid.cellWidth,
			-0.5f * m_grid.cellHeight, (m_grid.cellsY + 0.5f) * m_grid.cellHeight
		};
		for (Int plane = 0; plane < 4; ++plane)
		{
			RiverPolygon inside, outside;
			clipRiverPolygon(polygon, inside, plane / 2, boundaries[plane], plane % 2 == 0);
			clipRiverPolygon(polygon, outside, plane / 2, boundaries[plane], plane % 2 != 0);
			addPolygon(outside);
			polygon = inside;
		}
		if (polygon.count < 3)
			return;

		Real minY = polygon.vertices[0].y, maxY = minY;
		for (Int i = 1; i < polygon.count; ++i)
		{
			minY = std::min(minY, polygon.vertices[i].y);
			maxY = std::max(maxY, polygon.vertices[i].y);
		}
		// Cell edges sit on the shroud texel centers, half a cell past the cell index.
		const Int firstRow = std::max(-1, (Int)floor(minY / m_grid.cellHeight - 0.5f));
		const Int lastRow = std::min(m_grid.cellsY - 1, (Int)floor(maxY / m_grid.cellHeight - 0.5f));
		for (Int row = firstRow; row <= lastRow; ++row)
		{
			RiverPolygon lower, strip;
			clipRiverPolygon(polygon, lower, 1, (row + 0.5f) * m_grid.cellHeight, true);
			clipRiverPolygon(lower, strip, 1, (row + 1.5f) * m_grid.cellHeight, false);
			if (strip.count < 3)
				continue;
			Real minX = strip.vertices[0].x, maxX = minX;
			for (Int i = 1; i < strip.count; ++i)
			{
				minX = std::min(minX, strip.vertices[i].x);
				maxX = std::max(maxX, strip.vertices[i].x);
			}
			const Int firstColumn = std::max(-1, (Int)floor(minX / m_grid.cellWidth - 0.5f));
			const Int lastColumn = std::min(m_grid.cellsX - 1, (Int)floor(maxX / m_grid.cellWidth - 0.5f));
			for (Int column = firstColumn; column <= lastColumn; ++column)
			{
				RiverPolygon left, cell;
				clipRiverPolygon(strip, left, 0, (column + 0.5f) * m_grid.cellWidth, true);
				clipRiverPolygon(left, cell, 0, (column + 1.5f) * m_grid.cellWidth, false);
				addPolygon(cell);
			}
		}
	}

private:
	void addPolygon(const RiverPolygon &polygon)
	{
		for (Int i = 1; i + 1 < polygon.count; ++i)
		{
			m_batch.addVertex(polygon.vertices[0]);
			m_batch.addVertex(polygon.vertices[i]);
			m_batch.addVertex(polygon.vertices[i + 1]);
		}
	}

	const VertexFormatXYZNDUV2 *m_sources;
	RiverShroudGrid m_grid;
	RiverTriangleBatch &m_batch;
};

W3DRiver::W3DRiver() :
	m_texture(nullptr),
	m_alphaEdge(nullptr),
	m_pixelShader(0)
{
}

W3DRiver::~W3DRiver()
{
	DEBUG_ASSERTCRASH(m_pixelShader == 0, ("Release river device resources before destruction."));
	REF_PTR_RELEASE(m_texture);
	REF_PTR_RELEASE(m_alphaEdge);
}

void W3DRiver::init()
{
	if (!m_texture)
		m_texture = WW3DAssetManager::Get_Instance()->Get_Texture(TheWaterTransparency->m_standingWaterTexture.str());
	if (!m_alphaEdge)
		m_alphaEdge = WW3DAssetManager::Get_Instance()->Get_Texture("TWAlphaEdge.tga");
}

void W3DRiver::updateMapOverrides()
{
	if (m_texture && TheWaterTransparency->m_standingWaterTexture.compareNoCase(m_texture->Get_Texture_Name()) != 0)
	{
		REF_PTR_RELEASE(m_texture);
		m_texture = WW3DAssetManager::Get_Instance()->Get_Texture(TheWaterTransparency->m_standingWaterTexture.str());
	}
}

void W3DRiver::ReleaseResources()
{
	IDirect3DDevice8 *device = DX8Wrapper::_Get_D3D_Device8();
	if (m_pixelShader)
		device->DeletePixelShader(m_pixelShader);
	m_pixelShader = 0;
}

void W3DRiver::ReAcquireResources()
{
	ReleaseResources();
	if (W3DShaderManager::getChipset() >= DC_GENERIC_PIXEL_SHADER_1_1)
		createPixelShader();

	if (m_texture && !m_texture->Is_Initialized())
		m_texture->Init();
	if (m_alphaEdge && !m_alphaEdge->Is_Initialized())
		m_alphaEdge->Init();
}

void W3DRiver::createPixelShader()
{
	IDirect3DDevice8 *device = DX8Wrapper::_Get_D3D_Device8();
	static const DWORD riverWaterShader[] =
	{
		D3DPS_VERSION(1, 1),
		0x00000042, 0xb00f0000, // tex t0
		0x00000042, 0xb00f0001, // tex t1
		0x00000042, 0xb00f0002, // tex t2
		0x00000042, 0xb00f0003, // tex t3
		0x00000005, 0x80070000, 0x90e40000, 0xb0e40000, // mul r0.rgb, v0, t0 ; blend vertex color into t0.
		0x00000001, 0x80080000, 0xb0e40000, // mov r0.a, t0 ; keep vertex alpha from fading the base water.
		0x00000005, 0x800f0001, 0xb0e40001, 0xb0e40002, // mul r1, t1, t2
		0x00000002, 0x80070001, 0x80e40001, 0xb0e40003, // add r1.rgb, r1, t3
		0x00000005, 0x80070001, 0x80e40001, 0x90ff0000, // mul r1.rgb, r1, v0.a
		0x40000005, 0x80080000, 0x80e40000, 0xb0e40003, // +mul r0.a, r0, t3
		0x00000002, 0x80070000, 0x80e40000, 0x80e40001, // add r0.rgb, r0, r1
		D3DPS_END(),
	};
	device->CreatePixelShader(riverWaterShader, &m_pixelShader);
}

void W3DRiver::setupShader(const RenderSettings& settings) const
{
	IDirect3DDevice8 *device = DX8Wrapper::_Get_D3D_Device8();
	if (!TheWaterTransparency->m_additiveBlend)
		Renderer::Set_Shader(ShaderClass::_PresetAlphaShader);
	else
		Renderer::Set_Shader(ShaderClass::_PresetAdditiveShader);

	VertexMaterialClass* vmat = VertexMaterialClass::Get_Preset(VertexMaterialClass::PRELIT_DIFFUSE);
	Renderer::Set_Material(vmat);
	REF_PTR_RELEASE(vmat);
	m_texture->Get_Filter().Set_Mag_Filter(TextureFilterClass::FILTER_TYPE_BEST);
	m_texture->Get_Filter().Set_Min_Filter(TextureFilterClass::FILTER_TYPE_BEST);
	m_texture->Get_Filter().Set_Mip_Mapping(TextureFilterClass::FILTER_TYPE_BEST);

	Renderer::Apply_Render_State_Changes(); //force update of view and projection matrices
	DX8Wrapper::Set_DX8_Texture_Stage_State(0, D3DTSS_ALPHAOP, D3DTOP_ADD);
	if (!m_alphaEdge->Is_Initialized())
		m_alphaEdge->Init();
	Renderer::Bind_Texture_Raw(3, m_alphaEdge);
	DX8Wrapper::Set_DX8_Texture_Stage_State(3, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
	DX8Wrapper::Set_DX8_Texture_Stage_State(3, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
	Renderer::Set_Texture_Coord_Source(0, RenderTexcoordSource_MeshUV, 0);
	Renderer::Set_Texture_Coord_Source(1, RenderTexcoordSource_MeshUV, 0);
	Renderer::Set_Texture_Coord_Source(3, RenderTexcoordSource_MeshUV, 1);

	if (m_pixelShader)
	{
		if (!settings.sparkles->Is_Initialized())
			settings.sparkles->Init();
		Renderer::Bind_Texture_Raw(1, settings.sparkles);

		if (!settings.noise->Is_Initialized())
			settings.noise->Init();
		Renderer::Bind_Texture_Raw(2, settings.noise);

		DX8Wrapper::Set_DX8_Texture_Stage_State(1, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
		DX8Wrapper::Set_DX8_Texture_Stage_State(1, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);

		Renderer::Set_Texture_Coord_Source(2, RenderTexcoordSource_CameraSpacePosition);
		// Two output coordinates are used.
		Renderer::Set_Texture_Transform_Count(2, 2);
		DX8Wrapper::Set_DX8_Texture_Stage_State(2, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
		DX8Wrapper::Set_DX8_Texture_Stage_State(2, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);

		D3DXMATRIX curView;
		DX8Wrapper::_Get_DX8_Transform(D3DTS_VIEW, curView);
		D3DXMATRIX inv;
		float det;
		D3DXMatrixInverse(&inv, &det, &curView);
		D3DXMATRIX scale;
		D3DXMatrixScaling(&scale, NOISE_REPEAT_FACTOR, NOISE_REPEAT_FACTOR, 1);
		D3DXMATRIX destMatrix = inv * scale;
		D3DXMatrixTranslation(&scale, settings.phase, settings.phase, 0);
		destMatrix = destMatrix * scale;
		DX8Wrapper::_Set_DX8_Transform(D3DTS_TEXTURE2, destMatrix);
	}
	device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
	device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
	device->SetTextureStageState(1, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
	device->SetTextureStageState(1, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
	device->SetTextureStageState(2, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
	device->SetTextureStageState(2, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
	device->SetTextureStageState(3, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
	device->SetTextureStageState(3, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
	if (m_pixelShader)
	{
		device->SetPixelShaderConstant(0, D3DXVECTOR4(REFLECTION_FACTOR, REFLECTION_FACTOR, REFLECTION_FACTOR, 1.0f), 1);
		device->SetPixelShader(m_pixelShader);
	}
}

Bool W3DRiver::draw(PolygonTrigger* pTrig, const RenderSettings& settings, CameraClass* camera) const
{
	IDirect3DDevice8 *device = DX8Wrapper::_Get_D3D_Device8();
	const Int pointCount = pTrig->getNumPoints();
	const Int maxRiverPoints = (DynamicIBAccessClass::MAX_INDEX_COUNT / 6) * 2 + 1;
	// TheSuperHackers @bugfix arcticdolphin 12/10/2026 Preserve the original 16 bit dynamic-buffer source-point limit.
	DEBUG_ASSERTCRASH(pointCount <= maxRiverPoints, ("River has too many points to draw"));
	if (pointCount < 4 || pointCount > maxRiverPoints)
		return false;
	const Int rectangleCount = pointCount / 2 - 1;

	if (camera)
	{
		MinMaxAABoxClass bounds;
		bounds.Init_Empty();
		for (Int point = 0; point < pointCount; ++point)
		{
			const ICoord3D* position = pTrig->getPoint(point);
			bounds.Add_Point(Vector3(position->x, position->y, position->z));
		}
		if (camera->Cull_Box(AABoxClass(bounds)))
			return true;
	}

	Real shadeR = TheWaterTransparency->m_standingWaterColor.red;
	Real shadeG = TheWaterTransparency->m_standingWaterColor.green;
	Real shadeB = TheWaterTransparency->m_standingWaterColor.blue;

	//If the water color is not overridden, use legacy lighting code.
	if (shadeR == 1.0f && shadeG == 1.0f && shadeB == 1.0f)
	{
		shadeR = TheGlobalData->m_terrainAmbient[0].red;
		shadeG = TheGlobalData->m_terrainAmbient[0].green;
		shadeB = TheGlobalData->m_terrainAmbient[0].blue;

		//Add in diffuse lighting from each terrain light
		for (Int lightIndex = 0; lightIndex < TheGlobalData->m_numGlobalLights; lightIndex++)
		{
			if (-TheGlobalData->m_terrainLightPos[lightIndex].z > 0)
			{
				shadeR += -TheGlobalData->m_terrainLightPos[lightIndex].z * TheGlobalData->m_terrainDiffuse[lightIndex].red;
				shadeG += -TheGlobalData->m_terrainLightPos[lightIndex].z * TheGlobalData->m_terrainDiffuse[lightIndex].green;
				shadeB += -TheGlobalData->m_terrainLightPos[lightIndex].z * TheGlobalData->m_terrainDiffuse[lightIndex].blue;
			}
		}

		//Get water material colors
		Real waterShadeR = (settings.waterDiffuse & 0xff) / 255.0f;
		Real waterShadeG = ((settings.waterDiffuse >> 8) & 0xff) / 255.0f;
		Real waterShadeB = ((settings.waterDiffuse >> 16) & 0xff) / 255.0f;

		shadeR = shadeR * waterShadeR * 255.0f;
		shadeG = shadeG * waterShadeG * 255.0f;
		shadeB = shadeB * waterShadeB * 255.0f;
	}
	else
	{
		shadeR = shadeR * 255.0f;
		shadeG = shadeG * 255.0f;
		shadeB = shadeB * 255.0f;

		if (shadeR == 0 && shadeG == 0 && shadeB == 0)
		{
			//special case where we disable lighting
			shadeR = 255;
			shadeG = 255;
			shadeB = 255;
		}
	}

	Int diffuse = REAL_TO_INT(shadeB) | (REAL_TO_INT(shadeG) << 8) | (REAL_TO_INT(shadeR) << 16);

	//Keep diffuse from lighting calculations but substitute custom alpha
	diffuse |= settings.waterDiffuse & 0xff000000; //copy alpha/opacity from ini setting

	Int innerNdx = pTrig->getRiverStart();
	Int outerNdx = innerNdx + 1;

	Real endLen = 0;
	Real totalLen = 0;
	Int i;
	for (i = 0; i < pTrig->getNumPoints() - 1; i++)
	{
		ICoord3D innerPt = *pTrig->getPoint(i);
		ICoord3D outerPt = *pTrig->getPoint(i + 1);
		Real dx = innerPt.x - outerPt.x;
		Real dy = innerPt.y - outerPt.y;
		Real curLen = sqrt(dx * dx + dy * dy);
		totalLen += curLen;
		if (i == innerNdx) { endLen = curLen; }
	}

	Real lengthOfRiver = (totalLen / 2) - endLen;
	Real repeatCount = lengthOfRiver / (endLen);

	Real vScale = (Real)repeatCount / (Real)rectangleCount;

#define HEIGHT_TO_USE (0.5f)
	if (innerNdx >= pTrig->getNumPoints() - 1)
		return true;
	W3DShroud* shroud = TheTerrainRenderObject ? TheTerrainRenderObject->getShroud() : nullptr;
	//allocate 2 vertices per side
	SimpleVecClass<VertexFormatXYZNDUV2> vertices((rectangleCount + 1) * 2);
	{
		VertexFormatXYZNDUV2* vb = &vertices[0];

		Real constA = 3 * settings.phase;

		for (i = 0; i < (pTrig->getNumPoints() / 2); i++)
		{
			Real x, y;
			ICoord3D innerPt = *pTrig->getPoint(outerNdx);
			ICoord3D outerPt = *pTrig->getPoint(innerNdx);
			outerNdx++;
			innerNdx--;
			if (innerNdx < 0) { innerNdx = pTrig->getNumPoints() - 1; }
			if (outerNdx >= pTrig->getNumPoints()) { outerNdx = 0; }
			x = innerPt.x;
			y = innerPt.y;

			vb->x = x;
			vb->y = y;

			vb->z = innerPt.z;

			vb->diffuse = diffuse;

			Real wobbleConst = -settings.phase + vScale * (Real)i + WWMath::Fast_Sin(2 * PI * (vScale * (Real)i) - constA) / 22.0f;
			vb->v1 = wobbleConst;
			vb->u1 = HEIGHT_TO_USE;
			vb->v2 = wobbleConst;
			vb->u2 = 1.0f;
			vb->nx = 0;
			vb->ny = 0;
			vb->nz = 1.0f;
			vb++;

			x = outerPt.x;
			y = outerPt.y;

			vb->x = x;
			vb->y = y;
			vb->z = outerPt.z;

			vb->diffuse = diffuse;
			vb->v1 = wobbleConst;
			vb->u1 = 0;
			vb->v2 = wobbleConst;
			vb->u2 = 0;
			vb->nx = 0;
			vb->ny = 0;
			vb->nz = 1.0f;
			vb++;
		}
	}

	Matrix3D tm(1);

	Renderer::Set_Transform(RenderTransform_World, tm); //position the water surface
	Renderer::Set_Texture(0, m_texture); //set to blue

	setupShader(settings);

	//In additive blending we need to use the alpha at the edges of river to darken
	//rgb instead.
	// TheSuperHackers @info bobtista 11/12/2026 Destination factor One matches _PresetAdditiveShader set in setupShader.
	if (TheWaterTransparency->m_additiveBlend)
		Renderer::Set_Blend_Factors(RenderBlend_SrcAlpha, RenderBlend_One);

	if (m_pixelShader)
		device->SetPixelShader(m_pixelShader);
	DWORD cull;
	device->GetRenderState(D3DRS_CULLMODE, &cull);
	device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);

	if (wireframeForDebug) { Renderer::Set_Fill_Mode(RenderFillMode_Wireframe); }
	const RiverShroudGrid grid(shroud);
	RiverTriangleBatch batch(&vertices[0], shroud, shadeR, shadeG, shadeB, diffuse);
	RiverMeshBuilder builder(&vertices[0], grid, batch);
	for (i = 0; i < rectangleCount; ++i)
	{
		const Int first = i * 2;
		if (camera)
		{
			MinMaxAABoxClass bounds;
			bounds.Init_Empty();
			for (Int corner = first; corner < first + 4; ++corner)
				bounds.Add_Point(Vector3(vertices[corner].x, vertices[corner].y, vertices[corner].z));
			if (camera->Cull_Box(AABoxClass(bounds)))
				continue;
		}
		builder.addTriangle(first, first + 1, first + 3);
		builder.addTriangle(first, first + 3, first + 2);
	}
	batch.flush();
	if (wireframeForDebug) { Renderer::Set_Fill_Mode(RenderFillMode_Solid); }

	if (m_pixelShader)
		device->SetPixelShader(0);

	//restore blend mode to what W3D expects.
	if (TheWaterTransparency->m_additiveBlend)
		Renderer::Set_Blend_Factors(RenderBlend_One, RenderBlend_One);

	device->SetRenderState(D3DRS_CULLMODE, cull);

	return true;
}