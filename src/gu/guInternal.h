/*
 * PSP Software Development Kit - https://github.com/pspdev
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * Copyright (c) 2005 Jesper Svennevid
 */

#ifndef __guInternal_h__
#define __guInternal_h__

#include "pspgu.h"
// The legacy sceGuStart API has no buffer size. Only libpspgu's own
// translation units omit packet capacity checks. Public GUP stays bounded.
#define PSPGUP_GU_INTERNAL
#include "pspgup.h"
#undef PSPGUP_GU_INTERNAL

#ifdef GU_DEBUG
#include <assert.h>
#include <stdio.h>
#endif

typedef struct
{
	GuCallback sig;
	GuCallback fin;
	short signal_history[16];
	int signal_offset;
	int kernel_event_flag;
	int ge_callback_id;

	GuSwapBuffersCallback swapBuffersCallback;
	int swapBuffersBehaviour;
} GuSettings;

typedef struct GuContext
{
	SceGupContext packet;
	struct GuContext *parent;
	int mode;
	int active;
} GuContext;

typedef struct
{
	int pixel_size;
	int frame_width;
	void *frame_buffer;
	void *disp_buffer;
	void *depth_buffer;
	int depth_width;
	int width;
	int height;
} GuDrawBuffer;

extern GuContext gu_contexts[3];
extern int ge_list_executed[2];
extern void *ge_edram_address;
extern GuSettings gu_settings;
extern GuContext *gu_ctx;
extern int gu_init;
extern int gu_first_start;
extern int gu_display_on;
extern int gu_call_mode;
extern int gu_states;
extern GuDrawBuffer gu_draw_buffer;

void callbackSig(int id, void *arg);
void callbackFin(int id, void *arg);

typedef enum GECommand
{
	/* No operation */
	NOP = 0x0,			
	/* Vertex data */
	VADDR = PSP_GUP_VADDR,
	/* Index data */
	IADDR = PSP_GUP_IADDR,
	/* Draw Primitive */
	PRIM = PSP_GUP_PRIM,
	/* Draw Bezier surface */
	BEZIER = PSP_GUP_BEZIER,
	/* Draw Spline surface */
	SPLINE = PSP_GUP_SPLINE,
	/* Bounding Box */
	BOUNDING_BOX = PSP_GUP_BOUNDING_BOX,
	/* Jump */
	JUMP = PSP_GUP_JUMP,
	/* Conditional Jump */
	BJUMP = PSP_GUP_BJUMP,
	/* List Call */
	CALL = PSP_GUP_CALL,
	/* List Return */
	RET = PSP_GUP_RET,
	/* End reading */
	END = PSP_GUP_END,
	/* Signal interrupt */
	SIGNAL = PSP_GUP_SIGNAL,
	/* Finish drawing */
	FINISH = PSP_GUP_FINISH,
	/* Address base */
	BASE = PSP_GUP_BASE,
	/* Vertex type */
	VERTEX_TYPE = PSP_GUP_VERTEX_TYPE,
	/* Offset address */
	OFFSET_ADDR = 0x13, 
	/* Origin address */
	ORIGIN = 0x14,		
	/* Drawing region 1, origin */
	REGION1 = PSP_GUP_REGION1,
	/* Drawing region 2, end */
	REGION2 = PSP_GUP_REGION2,

	/* Lighting enable */
	LIGHTING_ENABLE = PSP_GUP_LIGHTING_ENABLE,
	/* Light 0 enable */
	LIGHT_ENABLE0 = PSP_GUP_LIGHT_ENABLE0,
	/* Light 1 enable */
	LIGHT_ENABLE1 = PSP_GUP_LIGHT_ENABLE1,
	/* Light 2 enable */
	LIGHT_ENABLE2 = PSP_GUP_LIGHT_ENABLE2,
	/* Light 3 enable */
	LIGHT_ENABLE3 = PSP_GUP_LIGHT_ENABLE3,
	/* Clipping enable */
	DEPTH_CLIP_ENABLE = PSP_GUP_DEPTH_CLIP_ENABLE,
	/* Culling enable */
	CULL_FACE_ENABLE = PSP_GUP_CULL_FACE_ENABLE,
	/* Texture mapping enable */
	TEXTURE_ENABLE = PSP_GUP_TEXTURE_ENABLE,
	/* Fog enable */
	FOG_ENABLE = PSP_GUP_FOG_ENABLE,
	/* Dithering enable */
	DITHER_ENABLE = PSP_GUP_DITHER_ENABLE,
	/* Alpha blending enable */
	ALPHA_BLEND_ENABLE = PSP_GUP_ALPHA_BLEND_ENABLE,
	/* Alpha testing enable */
	ALPHA_TEST_ENABLE = PSP_GUP_ALPHA_TEST_ENABLE,
	/* Z testing enable */
	Z_TEST_ENABLE = PSP_GUP_Z_TEST_ENABLE,
	/* Stencil testing enable */
	STENCIL_TEST_ENABLE = PSP_GUP_STENCIL_TEST_ENABLE,
	/* Anti-aliasing enable */
	ANTI_ALIAS_ENABLE = PSP_GUP_ANTI_ALIAS_ENABLE,
	/* Patch culling enable */
	PATCH_CULL_ENABLE = PSP_GUP_PATCH_CULL_ENABLE,
	/* Color testing enable */
	COLOR_TEST_ENABLE = PSP_GUP_COLOR_TEST_ENABLE,
	/* Logical operation enable */
	LOGIC_OP_ENABLE = PSP_GUP_LOGIC_OP_ENABLE,

	/* Bone matrix number */
	BONE_MATRIX_NUMBER = PSP_GUP_BONE_MATRIX_NUMBER,
	/* Bone matrix data */
	BONE_MATRIX_DATA = PSP_GUP_BONE_MATRIX_DATA,
	/* Morph weight 0 */
	MORPH_WEIGHT0 = PSP_GUP_MORPH_WEIGHT0,
	/* Morph weight 1 */
	MORPH_WEIGHT1 = 0x2d,	   
	/* Morph weight 2 */
	MORPH_WEIGHT2 = 0x2e,	   
	/* Morph weight 3 */
	MORPH_WEIGHT3 = 0x2f,	   
	/* Morph weight 4 */
	MORPH_WEIGHT4 = 0x30,	   
	/* Morph weight 5 */
	MORPH_WEIGHT5 = 0x31,	   
	/* Morph weight 6 */
	MORPH_WEIGHT6 = 0x32,	   
	/* Morph weight 7 */
	MORPH_WEIGHT7 = 0x33,	   

	/* Patch division count */
	PATCH_DIVISION = PSP_GUP_PATCH_DIVISION,
	/* Patch primitive type */
	PATCH_PRIMITIVE = PSP_GUP_PATCH_PRIMITIVE,
	/* Patch facing */
	PATCH_FACING = PSP_GUP_PATCH_FACING,
	/* World matrix number */
	WORLD_MATRIX_NUMBER = PSP_GUP_WORLD_MATRIX_NUMBER,
	/* World matrix data */
	WORLD_MATRIX_DATA = PSP_GUP_WORLD_MATRIX_DATA,
	/* View matrix number */
	VIEW_MATRIX_NUMBER = PSP_GUP_VIEW_MATRIX_NUMBER,
	/* View matrix data */
	VIEW_MATRIX_DATA = PSP_GUP_VIEW_MATRIX_DATA,
	/* Projection matrix number */
	PROJ_MATRIX_NUMBER = PSP_GUP_PROJ_MATRIX_NUMBER,
	/* Projection matrix data */
	PROJ_MATRIX_DATA = PSP_GUP_PROJ_MATRIX_DATA,
	/* Texture generation matrix number */
	TGEN_MATRIX_NUMBER = PSP_GUP_TGEN_MATRIX_NUMBER,
	/* Texture generation matrix data */
	TGEN_MATRIX_DATA = PSP_GUP_TGEN_MATRIX_DATA,

	/* Viewport X scale */
	VIEWPORT_X_SCALE = PSP_GUP_VIEWPORT_X_SCALE,
	/* Viewport Y scale */
	VIEWPORT_Y_SCALE = PSP_GUP_VIEWPORT_Y_SCALE,
	/* Viewport Z scale */
	VIEWPORT_Z_SCALE = PSP_GUP_VIEWPORT_Z_SCALE,
	/* Viewport X center */
	VIEWPORT_X_CENTER = PSP_GUP_VIEWPORT_X_CENTER,
	/* Viewport Y center */
	VIEWPORT_Y_CENTER = PSP_GUP_VIEWPORT_Y_CENTER,
	/* Viewport Z center */
	VIEWPORT_Z_CENTER = PSP_GUP_VIEWPORT_Z_CENTER,
	/* Texture scale U */
	TEX_SCALE_U = PSP_GUP_TEX_SCALE_U,
	/* Texture scale V */
	TEX_SCALE_V = PSP_GUP_TEX_SCALE_V,
	/* Texture offset U */
	TEX_OFFSET_U = PSP_GUP_TEX_OFFSET_U,
	/* Texture offset V */
	TEX_OFFSET_V = PSP_GUP_TEX_OFFSET_V,
	/* Screen Offset X */
	OFFSET_X = PSP_GUP_OFFSET_X,
	/* Screen Offset Y */
	OFFSET_Y = PSP_GUP_OFFSET_Y,

	/* Shade mode */
	SHADE_MODE = PSP_GUP_SHADE_MODE,
	/* Normal reverse */
	NORMAL_REVERSE = PSP_GUP_NORMAL_REVERSE,
	/* Material color */
	MATERIAL_COLOR = PSP_GUP_MATERIAL_COLOR,
	/* Material emissive */
	MATERIAL_EMISSIVE = PSP_GUP_MATERIAL_EMISSIVE,
	/* Ambient color */
	AMBIENT_COLOR = PSP_GUP_AMBIENT_COLOR,
	/* Material diffuse */
	MATERIAL_DIFFUSE = PSP_GUP_MATERIAL_DIFFUSE,
	/* Material specular */
	MATERIAL_SPECULAR = PSP_GUP_MATERIAL_SPECULAR,
	/* Ambient alpha */
	AMBIENT_ALPHA = PSP_GUP_AMBIENT_ALPHA,
	/* Material specular coefficient */
	MATERIAL_SPECULAR_COEF = PSP_GUP_MATERIAL_SPECULAR_COEF,
	/* Ambient light color */
	AMBIENT_LIGHT_COLOR = PSP_GUP_AMBIENT_LIGHT_COLOR,
	/* Ambient light alpha */
	AMBIENT_LIGHT_ALPHA = PSP_GUP_AMBIENT_LIGHT_ALPHA,
	/* Light mode */
	LIGHT_MODE = PSP_GUP_LIGHT_MODE,

	/* Light type 0 */
	LIGHT_TYPE0 = PSP_GUP_LIGHT_TYPE0,
	/* Light type 1 */
	LIGHT_TYPE1 = 0x60, 
	/* Light type 2 */
	LIGHT_TYPE2 = 0x61, 
	/* Light type 3 */
	LIGHT_TYPE3 = 0x62, 
	/* Light 0 X */
	LIGHT0_X = PSP_GUP_LIGHT0_X,
	/* Light 0 Y */
	LIGHT0_Y = PSP_GUP_LIGHT0_Y,
	/* Light 0 Z */
	LIGHT0_Z = PSP_GUP_LIGHT0_Z,
	/* Light 1 X */
	LIGHT1_X = 0x66,	
	/* Light 1 Y */
	LIGHT1_Y = 0x67,	
	/* Light 1 Z */
	LIGHT1_Z = 0x68,	
	/* Light 2 X */
	LIGHT2_X = 0x69,	
	/* Light 2 Y */
	LIGHT2_Y = 0x6a,	
	/* Light 2 Z */
	LIGHT2_Z = 0x6b,	
	/* Light 3 X */
	LIGHT3_X = 0x6c,	
	/* Light 3 Y */
	LIGHT3_Y = 0x6d,	
	/* Light 3 Z */
	LIGHT3_Z = 0x6e,	

	/* Light 0 direction X */
	LIGHT0_DIRECTION_X = PSP_GUP_LIGHT0_DIRECTION_X,
	/* Light 0 direction Y */
	LIGHT0_DIRECTION_Y = PSP_GUP_LIGHT0_DIRECTION_Y,
	/* Light 0 direction Z */
	LIGHT0_DIRECTION_Z = PSP_GUP_LIGHT0_DIRECTION_Z,
	/* Light 1 direction X */
	LIGHT1_DIRECTION_X = 0x72, 
	/* Light 1 direction Y */
	LIGHT1_DIRECTION_Y = 0x73, 
	/* Light 1 direction Z */
	LIGHT1_DIRECTION_Z = 0x74, 
	/* Light 2 direction X */
	LIGHT2_DIRECTION_X = 0x75, 
	/* Light 2 direction Y */
	LIGHT2_DIRECTION_Y = 0x76, 
	/* Light 2 direction Z */
	LIGHT2_DIRECTION_Z = 0x77, 
	/* Light 3 direction X */
	LIGHT3_DIRECTION_X = 0x78, 
	/* Light 3 direction Y */
	LIGHT3_DIRECTION_Y = 0x79, 
	/* Light 3 direction Z */
	LIGHT3_DIRECTION_Z = 0x7a, 

	/* Light 0 constant attenuation */
	LIGHT0_CONSTANT_ATTEN = PSP_GUP_LIGHT0_CONSTANT_ATTEN,
	/* Light 0 linear attenuation */
	LIGHT0_LINEAR_ATTEN = PSP_GUP_LIGHT0_LINEAR_ATTEN,
	/* Light 0 quadratic attenuation */
	LIGHT0_QUADRATIC_ATTEN = PSP_GUP_LIGHT0_QUADRATIC_ATTEN,
	/* Light 1 constant attenuation */
	LIGHT1_CONSTANT_ATTEN = 0x7e,  
	/* Light 1 linear attenuation */
	LIGHT1_LINEAR_ATTEN = 0x7f,	   
	/* Light 1 quadratic attenuation */
	LIGHT1_QUADRATIC_ATTEN = 0x80, 
	/* Light 2 constant attenuation */
	LIGHT2_CONSTANT_ATTEN = 0x81,  
	/* Light 2 linear attenuation */
	LIGHT2_LINEAR_ATTEN = 0x82,	   
	/* Light 2 quadratic attenuation */
	LIGHT2_QUADRATIC_ATTEN = 0x83, 
	/* Light 3 constant attenuation */
	LIGHT3_CONSTANT_ATTEN = 0x84,  
	/* Light 3 linear attenuation */
	LIGHT3_LINEAR_ATTEN = 0x85,	   
	/* Light 3 quadratic attenuation */
	LIGHT3_QUADRATIC_ATTEN = 0x86, 

	/* Light 0 exponent attenuation */
	LIGHT0_EXPONENT_ATTEN = PSP_GUP_LIGHT0_EXPONENT_ATTEN,
	/* Light 1 exponent attenuation */
	LIGHT1_EXPONENT_ATTEN = 0x88, 
	/* Light 2 exponent attenuation */
	LIGHT2_EXPONENT_ATTEN = 0x89, 
	/* Light 3 exponent attenuation */
	LIGHT3_EXPONENT_ATTEN = 0x8a, 

	/* Light 0 cutoff attenuation */
	LIGHT0_CUTOFF_ATTEN = PSP_GUP_LIGHT0_CUTOFF_ATTEN,
	/* Light 1 cutoff attenuation */
	LIGHT1_CUTOFF_ATTEN = 0x8c, 
	/* Light 2 cutoff attenuation */
	LIGHT2_CUTOFF_ATTEN = 0x8d, 
	/* Light 3 cutoff attenuation */
	LIGHT3_CUTOFF_ATTEN = 0x8e, 

	/* Light 0 ambient */
	LIGHT0_AMBIENT = PSP_GUP_LIGHT0_AMBIENT,
	/* Light 0 diffuse */
	LIGHT0_DIFFUSE = PSP_GUP_LIGHT0_DIFFUSE,
	/* Light 0 specular */
	LIGHT0_SPECULAR = PSP_GUP_LIGHT0_SPECULAR,
	/* Light 1 ambient */
	LIGHT1_AMBIENT = 0x92,	
	/* Light 1 diffuse */
	LIGHT1_DIFFUSE = 0x93,	
	/* Light 1 specular */
	LIGHT1_SPECULAR = 0x94, 
	/* Light 2 ambient */
	LIGHT2_AMBIENT = 0x95,	
	/* Light 2 diffuse */
	LIGHT2_DIFFUSE = 0x96,	
	/* Light 2 specular */
	LIGHT2_SPECULAR = 0x97, 
	/* Light 3 ambient */
	LIGHT3_AMBIENT = 0x98,	
	/* Light 3 diffuse */
	LIGHT3_DIFFUSE = 0x99,	
	/* Light 3 specular */
	LIGHT3_SPECULAR = 0x9a, 

	/* Culling */
	CULL = PSP_GUP_CULL,

	/* Frame buffer pointer */
	FRAME_BUF_PTR = PSP_GUP_FRAME_BUF_PTR,
	/* Frame buffer width */
	FRAME_BUF_WIDTH = PSP_GUP_FRAME_BUF_WIDTH,
	/* Z buffer pointer */
	Z_BUF_PTR = PSP_GUP_Z_BUF_PTR,
	/* Z buffer width */
	Z_BUF_WIDTH = PSP_GUP_Z_BUF_WIDTH,

	/* Texture address 0 */
	TEX_ADDR0 = PSP_GUP_TEX_ADDR0,
	/* Texture address 1 */
	TEX_ADDR1 = 0xa1,	   
	/* Texture address 2 */
	TEX_ADDR2 = 0xa2,	   
	/* Texture address 3 */
	TEX_ADDR3 = 0xa3,	   
	/* Texture address 4 */
	TEX_ADDR4 = 0xa4,	   
	/* Texture address 5 */
	TEX_ADDR5 = 0xa5,	   
	/* Texture address 6 */
	TEX_ADDR6 = 0xa6,	   
	/* Texture address 7 */
	TEX_ADDR7 = 0xa7,	   
	/* Texture buffer width 0 */
	TEX_BUF_WIDTH0 = PSP_GUP_TEX_BUF_WIDTH0,
	/* Texture buffer width 1 */
	TEX_BUF_WIDTH1 = 0xa9, 
	/* Texture buffer width 2 */
	TEX_BUF_WIDTH2 = 0xaa, 
	/* Texture buffer width 3 */
	TEX_BUF_WIDTH3 = 0xab, 
	/* Texture buffer width 4 */
	TEX_BUF_WIDTH4 = 0xac, 
	/* Texture buffer width 5 */
	TEX_BUF_WIDTH5 = 0xad, 
	/* Texture buffer width 6 */
	TEX_BUF_WIDTH6 = 0xae, 
	/* Texture buffer width 7 */
	TEX_BUF_WIDTH7 = 0xaf, 

	/* CLUT buffer pointer */
	CLUT_BUF_PTR = PSP_GUP_CLUT_BUF_PTR,
	/* CLUT buffer width */
	CLUT_BUF_WIDTH = PSP_GUP_CLUT_BUF_WIDTH,

	/* Transfer source */
	TRANSFER_SRC = PSP_GUP_TRANSFER_SRC,
	/* Transfer source width */
	TRANSFER_SRC_W = PSP_GUP_TRANSFER_SRC_W,
	/* Transfer destination */
	TRANSFER_DST = PSP_GUP_TRANSFER_DST,
	/* Transfer destination width */
	TRANSFER_DST_W = PSP_GUP_TRANSFER_DST_W,

	/* Texture size 0 */
	TEX_SIZE0 = PSP_GUP_TEX_SIZE0,
	/* Texture size 1 */
	TEX_SIZE1 = 0xb9, 
	/* Texture size 2 */
	TEX_SIZE2 = 0xba, 
	/* Texture size 3 */
	TEX_SIZE3 = 0xbb, 
	/* Texture size 4 */
	TEX_SIZE4 = 0xbc, 
	/* Texture size 5 */
	TEX_SIZE5 = 0xbd, 
	/* Texture size 6 */
	TEX_SIZE6 = 0xbe, 
	/* Texture size 7 */
	TEX_SIZE7 = 0xbf, 

	/* Texture map mode */
	TEX_MAP_MODE = PSP_GUP_TEX_MAP_MODE,
	/* Texture shade mapping */
	TEX_SHADE_MAPPING = PSP_GUP_TEX_SHADE_MAPPING,
	/* Texture mode */
	TEX_MODE = PSP_GUP_TEX_MODE,
	/* Texture format */
	TEX_FORMAT = PSP_GUP_TEX_FORMAT,
	/* Load CLUT */
	CLUT_LOAD = PSP_GUP_CLUT_LOAD,
	/* CLUT format */
	CLUT_FORMAT = PSP_GUP_CLUT_FORMAT,
	/* Texture filter */
	TEX_FILTER = PSP_GUP_TEX_FILTER,
	/* Texture wrap */
	TEX_WRAP = PSP_GUP_TEX_WRAP,
	/* Texture level */
	TEX_LEVEL = PSP_GUP_TEX_LEVEL,
	/* Texture function */
	TEX_FUNC = PSP_GUP_TEX_FUNC,
	/* Texture environment color */
	TEX_ENV_COLOR = PSP_GUP_TEX_ENV_COLOR,
	/* Texture flush */
	TEX_FLUSH = PSP_GUP_TEX_FLUSH,
	/* Texture sync */
	TEX_SYNC = PSP_GUP_TEX_SYNC,

	/* Fog 1 */
	FOG1 = PSP_GUP_FOG1,
	/* Fog 2 */
	FOG2 = PSP_GUP_FOG2,
	/* Fog color */
	FOG_COLOR = PSP_GUP_FOG_COLOR,
	/* Texture LOD slope */
	TEX_LOD_SLOPE = PSP_GUP_TEX_LOD_SLOPE,

	/* Frame buffer pixel format */
	FRAMEBUF_PIX_FORMAT = PSP_GUP_FRAMEBUF_PIX_FORMAT,
	/* Clear mode */
	CLEAR_MODE = PSP_GUP_CLEAR_MODE,
	/* Scissor 1 */
	SCISSOR1 = PSP_GUP_SCISSOR1,
	/* Scissor 2 */
	SCISSOR2 = PSP_GUP_SCISSOR2,

	/* Minimum Z */
	MIN_Z = PSP_GUP_MIN_Z,
	/* Maximum Z */
	MAX_Z = PSP_GUP_MAX_Z,
	/* Color test */
	COLOR_TEST = PSP_GUP_COLOR_TEST,
	/* Color reference */
	COLOR_REF = PSP_GUP_COLOR_REF,
	/* Color test mask */
	COLOR_TESTMASK = PSP_GUP_COLOR_TESTMASK,
	/* Alpha test */
	ALPHA_TEST = PSP_GUP_ALPHA_TEST,
	/* Stencil test */
	STENCIL_TEST = PSP_GUP_STENCIL_TEST,
	/* Stencil operation */
	STENCIL_OP = PSP_GUP_STENCIL_OP,
	/* Z test */
	Z_TEST = PSP_GUP_Z_TEST,
	/* Blend mode */
	BLEND_MODE = PSP_GUP_BLEND_MODE,
	/* Blend fixed A */
	BLEND_FIXED_A = PSP_GUP_BLEND_FIXED_A,
	/* Blend fixed B */
	BLEND_FIXED_B = PSP_GUP_BLEND_FIXED_B,
	/* Dither 0 */
	DITH0 = PSP_GUP_DITH0,
	/* Dither 1 */
	DITH1 = PSP_GUP_DITH1,
	/* Dither 2 */
	DITH2 = PSP_GUP_DITH2,
	/* Dither 3 */
	DITH3 = PSP_GUP_DITH3,

	/* Logical operation */
	LOGIC_OP = PSP_GUP_LOGIC_OP,
	/* Z mask */
	Z_MASK = PSP_GUP_Z_MASK,
	/* Mask color */
	MASK_COLOR = PSP_GUP_MASK_COLOR,
	/* Mask alpha */
	MASK_ALPHA = PSP_GUP_MASK_ALPHA,

	/* Transfer start */
	TRANSFER_START = PSP_GUP_TRANSFER_START,
	/* Transfer source offset */
	TRANSFER_SRC_OFFSET = PSP_GUP_TRANSFER_SRC_OFFSET,
	/* Transfer destination offset */
	TRANSFER_DST_OFFSET = PSP_GUP_TRANSFER_DST_OFFSET,
	/* Transfer format */
	TRANSFER_FORMAT = 0xed,		
	/* Transfer size */
	TRANSFER_SIZE = PSP_GUP_TRANSFER_SIZE,

	/* Transfer flip */
	TRANSFER_FLIP = 0xef,				   
	/* Transfer out size */
	TRANSFER_OUT_SIZE = 0xf0,			   
	/* Transfer out format */
	TRANSFER_OUT_FORMAT = 0xf1,			   
	/* Vertex weight */
	VERTEX_WEIGHT = 0xf2,				   
	/* Vertex weight address */
	VERTEX_WEIGHT_ADDR = 0xf3,			   
	/* Vertex weight size */
	VERTEX_WEIGHT_SIZE = 0xf4,			   
	/* Vertex weight type */
	VERTEX_WEIGHT_TYPE = 0xf5,			   
	/* Vertex weight model */
	VERTEX_WEIGHT_MODEL = 0xf6,			   
	/* Vertex weight normalize */
	VERTEX_WEIGHT_NORMALIZE = 0xf7,		   
	/* Vertex weight offset */
	VERTEX_WEIGHT_OFFSET = 0xf8,		   
	/* Vertex weight scale */
	VERTEX_WEIGHT_SCALE = 0xf9,			   
	/* Vertex weight matrix */
	VERTEX_WEIGHT_MATRIX = 0xfa,		   
	/* Vertex weight matrix address */
	VERTEX_WEIGHT_MATRIX_ADDR = 0xfb,	   
	/* Vertex weight matrix size */
	VERTEX_WEIGHT_MATRIX_SIZE = 0xfc,	   
	/* Vertex weight matrix type */
	VERTEX_WEIGHT_MATRIX_TYPE = 0xfd,	   
	/* Vertex weight matrix model */
	VERTEX_WEIGHT_MATRIX_MODEL = 0xfe,	   
	/* Vertex weight matrix normalize */
	VERTEX_WEIGHT_MATRIX_NORMALIZE = 0xff, 
} GECommand;

static inline int _sceGuUpdateStallAddr(void)
{
	// GU_DIRECT is zero. Keep the GE stalled until all jumps are patched.
	if ((gu_ctx->mode | gu_ctx->packet.objects.depth) == 0)
	{
		int res = sceGeListUpdateStallAddr(ge_list_executed[0], gu_ctx->packet.current);
		if (res < 0)
			return res;
	}
	return 0;
}

#endif
