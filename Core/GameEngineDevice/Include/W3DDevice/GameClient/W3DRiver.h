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

#pragma once

class CameraClass;
class PolygonTrigger;
class TextureClass;

class W3DRiver
{
public:
	W3DRiver();
	~W3DRiver();

	void init();
	void updateMapOverrides();
	void ReleaseResources();
	void ReAcquireResources();
	TextureClass *getTexture() const { return m_texture; }
	Bool hasPixelShader() const { return m_pixelShader != 0; }

	struct RenderSettings
	{
		TextureClass *noise;
		TextureClass *sparkles;
		Real phase;
		UnsignedInt waterDiffuse;
	};

	Bool draw(PolygonTrigger *polygon, const RenderSettings &settings, CameraClass *camera) const;

private:
	W3DRiver(const W3DRiver &);
	W3DRiver &operator=(const W3DRiver &);

	void createPixelShader();
	void setupShader(const RenderSettings &settings) const;

	TextureClass *m_texture;
	TextureClass *m_alphaEdge;
	DWORD m_pixelShader;
};
