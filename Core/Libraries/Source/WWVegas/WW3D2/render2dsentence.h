/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2025 Electronic Arts Inc.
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

 /***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : WW3D                                                         *
 *                                                                                             *
 *                     $Archive:: /Commando/Code/ww3d2/render2dsentence.h                     $*
 *                                                                                             *
 *                       Author:: Greg Hjelstrom                                               *
 *                                                                                             *
 *                     $Modtime:: 8/29/01 10:58a                                              $*
 *                                                                                             *
 *                    $Revision:: 6                                                           $*
 *                                                                                             *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#pragma once

#include "WWLib/always.h"
#include "WW3D2/render2d.h"
#include "WWLib/Vector.h"
#include "WWMath/vector2i.h"
#include "WWLib/wwstring.h"
#include "WWLib/win.h"

/*
** FontCharsClass
*/
class	SurfaceClass;

//
//	Private data structures
//
class FontCharsClassCharDataStruct
{
	W3DMPO_CODE(FontCharsClassCharDataStruct)
public:
	WCHAR				Value;
	short				Width;
	uint8 *			Buffer;
};

// TheSuperHackers @tweak Glyph blocks are sized from the font's own glyph cell so that both the
// relative waste and the allocation count stay bounded at any point size. GLYPH_BLOCK_MIN_BYTES
// holds as many glyphs as the original fixed 64KB block did at one texel (2 bytes) per pixel,
// which keeps Arial up to roughly 19 point at the original density. GLYPH_BLOCK_MAX_BYTES
// bounds the allocation count for very large fonts, and only engages for Arial above roughly 80 point.
enum
{
	GLYPH_BLOCK_MIN_BYTES = 32768,
	GLYPH_BLOCK_MAX_BYTES = 524288,
	GLYPH_BLOCK_TARGET_CELLS = 16
};

class FontCharsBuffer
{
public:
	FontCharsBuffer() : Length( 0 ), Buffer( nullptr ) {}
	FontCharsBuffer( int length, uint8 *buffer ) : Length( length ), Buffer( buffer ) {}

	bool operator== (const FontCharsBuffer &src) const { return Length == src.Length && Buffer == src.Buffer; }
	bool operator!= (const FontCharsBuffer &src) const { return !(*this == src); }

	int				Length;
	uint8 *			Buffer;
};


class FontCharsClass : public RefCountClass
{
	W3DMPO_CODE(FontCharsClass)

public:
	FontCharsClass();
	virtual ~FontCharsClass() override;

	// TR: Hack for unicode font support
	FontCharsClass					*AlternateUnicodeFont;


	bool	Initialize_GDI_Font( const char *font_name, int point_size, bool is_bold );
	bool	Is_Font( const char *font_name, int point_size, bool is_bold );
	const char * Get_Name()			{ return Name; }

	int	Get_Char_Height()			{ return CharHeight; }
	int	Get_Char_Width( WCHAR ch );
	int	Get_Char_Spacing( WCHAR ch );

	int Get_Extra_Overlap() {return PixelOverlap;}

	void	Blit_Char( WCHAR ch, uint16 *dest_ptr, int dest_stride, int x, int y );

	void	Free_Glyph_Cache();

private:

	//
	//	Private methods
	//
	bool							Create_GDI_Font( const char *font_name );
	void							Free_GDI_Font();
	const FontCharsClassCharDataStruct *	Store_GDI_Char( WCHAR ch );
	void							Update_Current_Buffer( int char_width );
	const FontCharsClassCharDataStruct	*	Get_Char_Data( WCHAR ch );
	const FontCharsClass *			Get_Char_Font( WCHAR ch ) const;

	void							Grow_Unicode_Array( WCHAR ch );
	void							Free_Character_Arrays();

	//
	//	Private member data
	//
	StringClass							Name;
	DynamicVectorClass<FontCharsBuffer>	BufferList;
	int									CurrPixelOffset;
	int									CharHeight;
	int									CharAscent;
	int									CharOverhang;
	int									PixelOverlap;
	int									GlyphBitmapWidth; // extents of the GDI scratch bitmap, derived from the font metrics
	int									GlyphBitmapHeight;
	int									GlyphCellBytes; // worst case bytes for one glyph of this font
	int									GlyphBlockBytes; // size the glyph blocks ramp up to
	int									PointSize;
	StringClass							GDIFontName;
	HFONT									OldGDIFont;
	HBITMAP								OldGDIBitmap;
	HBITMAP								GDIBitmap;
	HFONT									GDIFont;
	uint8 *								GDIBitmapBits;
	HDC									MemDC;
	FontCharsClassCharDataStruct *					ASCIICharArray[256];
	FontCharsClassCharDataStruct **					UnicodeCharArray;
	uint16								FirstUnicodeChar;
	uint16								LastUnicodeChar;
	bool									IsBold;
};

/*
** Render2DSentenceClass
*/
class Render2DSentenceClass {
public:
	//Render2DSentenceClass( FontCharsClass * font );
	Render2DSentenceClass();
	~Render2DSentenceClass();

	void				Render ();
	virtual	void	Reset ();
	void				Reset_Polys ();

	FontCharsClass *	Peek_Font()						{ return Font; }
	void	Set_Font( FontCharsClass *font );

	void	Set_Location( const Vector2 & loc );
	void	Set_Base_Location( const Vector2 & loc );
	bool	Set_Wrapping_Width (float width)					{ if(WrapWidth == width)
																											return false;
																										WrapWidth = width;
																										return true;	}
	bool	Set_Word_Wrap_Centered( bool isCentered ) { if(Centered == isCentered)
																											return false;
																										Centered = isCentered;
																										return true;}
	void Set_Hot_Key_Parse( bool parseHotKey ){ ParseHotKey = parseHotKey; }
	void Set_Use_Hard_Word_Wrap( bool useHardWrap){ useHardWordWrap = useHardWrap;	}
	//
	// Clipping support
	//
	void	Set_Clipping_Rect( const RectClass &rect )	{ ClipRect = rect; IsClippedEnabled = true; }
	bool	Is_Clipping_Enabled() const				{ return IsClippedEnabled; }
	void	Enable_Clipping( bool onoff )						{ IsClippedEnabled = onoff; }

	//
	//	Shader modification support
	//
	void			Make_Additive ();
	ShaderClass	Get_Shader () const						{ return Shader; }
	void			Set_Shader (ShaderClass shader);

//	void	Draw_Block( const RectClass & screen, unsigned long color = 0xFFFFFFFF );

	const RectClass & Get_Draw_Extents()			{ return DrawExtents; }
//	const RectClass & Get_Total_Extents()			{ return TotalExtents; }
//	const Vector2 & Get_Cursor()						{ return Cursor; }

	Vector2	Get_Text_Extents( const WCHAR * text );
	Vector2	Get_Formatted_Text_Extents( const WCHAR * text );

	//
	//	Sentence control
	//
	void	Build_Sentence (const WCHAR *text, int *hkX, int *hkY);
	void	Draw_Sentence (uint32 color = 0xFFFFFFFF);
	bool	Has_Sentence_Data () const						{ return SentenceData.Count () > 0; }

	//
	//	Texture hint
	//
	void	Set_Texture_Size_Hint( int hint )				{ TextureSizeHint = hint; }
	int	Get_Texture_Size_Hint() const				{ return TextureSizeHint; }

private:

	//
	//	Private structures
	//
	struct SentenceDataStruct {
		SurfaceClass *		Surface;
		RectClass			ScreenRect;
		RectClass			UVRect;

		bool operator== (const SentenceDataStruct &src)	{ return false; }
		bool operator!= (const SentenceDataStruct &src)	{ return true; }
	};

	struct PendingSurfaceStruct {
		SurfaceClass *								Surface;
		DynamicVectorClass<Render2DClass *>	Renderers;

		bool operator== (const PendingSurfaceStruct &src)	{ return false; }
		bool operator!= (const PendingSurfaceStruct &src)	{ return true; }
	};

	struct RendererDataStruct {
		Render2DClass *	Renderer;
		SurfaceClass *		Surface;

		bool operator== (const RendererDataStruct &src)	{ return false; }
		bool operator!= (const RendererDataStruct &src)	{ return true; }
	};

	struct LineStruct {
		const WCHAR *		End;			// where the next line starts
		int					Width;		// width of the line as its rules count it
		bool					IsLast;		// no line follows
		bool					HasHotKey;	// the line has a hot key marker, set by Get_Line_Centered only
	};

	//
	//	Private methods
	//
	void	Reset_Sentence_Data ();
	void	Build_Textures ();
	void	Record_Sentence_Chunk ();
	void	Allocate_New_Surface (const WCHAR *text, bool justCalcExtents = false);
	void	Release_Pending_Surfaces ();
	void	Get_Line (const WCHAR *text, bool wrapped, LineStruct &line) const;
	void	Get_Line_Centered (const WCHAR *text, LineStruct &line) const;
	void	Build_Sentence_Centered (const WCHAR *text, int *hkX, int *hkY);
	Vector2	Build_Sentence_Not_Centered (const WCHAR *text, int *hkX, int *hkY,bool justCalcExtents = false );
	//
	//	Private member data
	//
	DynamicVectorClass<SentenceDataStruct>		SentenceData;
	DynamicVectorClass<PendingSurfaceStruct>	PendingSurfaces;
	DynamicVectorClass<RendererDataStruct>		Renderers;
	FontCharsClass	*						Font;
	Vector2											BaseLocation;
	Vector2											Location;
	Vector2											Cursor;
	Vector2i										TextureOffset;
	int													TextureStartX;
	int													CurrTextureSize;
	int													TextureSizeHint;
	SurfaceClass *							CurSurface;
	float												WrapWidth;
	bool												Centered;			// Determines whether or not to center each line
	RectClass										ClipRect;
	RectClass										DrawExtents;
	bool												IsClippedEnabled;
	bool												ParseHotKey;
	bool												useHardWordWrap;

	uint16 *										LockedPtr;
	int													LockedStride;
	TextureClass *							CurTexture;
	ShaderClass									Shader;
};
