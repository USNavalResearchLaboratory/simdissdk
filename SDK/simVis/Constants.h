/* -*- mode: c++ -*- */
/****************************************************************************
 *****                                                                  *****
 *****                   Classification: UNCLASSIFIED                   *****
 *****                    Classified By:                                *****
 *****                    Declassify On:                                *****
 *****                                                                  *****
 ****************************************************************************
 *
 *
 * Developed by: Naval Research Laboratory, Tactical Electronic Warfare Div.
 *               EW Modeling & Simulation, Code 5773
 *               4555 Overlook Ave.
 *               Washington, D.C. 20375-5339
 *
 * License for source code is in accompanying LICENSE.txt file. If you did
 * not receive a LICENSE.txt with this code, email simdis@us.navy.mil.
 *
 * The U.S. Government retains all rights to use, duplicate, distribute,
 * disclose, or release this software.
 *
 */
#ifndef SIMVIS_CONSTANTS_H
#define SIMVIS_CONSTANTS_H 1

#include <string>
#include "osgDB/Callbacks"
#include "simCore/Common/Common.h"
#include "osg/GL"

namespace simVis
{
  // Laser and AnimatedLine line constants:

  /** Maximum length for most Laser and AnimatedLine line segments, in meters */
  static const double MAX_SEGMENT_LENGTH = 5000.0; // meters

  /**
   * Maximum number of segments to subdivide the length of a Laser or AnimatedLine.
   * Will never have more than MAX_NUM_SEGMENTS segments.
   * Prevents excessive subdivision of extremely long lines, choking CPU.
   * Overrides MAX_SEGMENT_LENGTH, so that segments may be longer than MAX_SEGMENT_LENGTH.
   */
  static const unsigned int MAX_NUM_SEGMENTS = 50;

  /**
   * Minimum number of segments to divide the length of a Laser or AnimatedLine.
   * Will never have fewer than MIN_NUM_SEGMENTS segments.
   * Increase this value to reduce the impact of Logarithmic Depth Buffer on long lines that
   * cross through the near plane.  LDB will clip segments too early in some cases, so
   * larger values reduce the impact of the problem at the cost of CPU.
   */
  static const unsigned int MIN_NUM_SEGMENTS = 4;

  /** Minimum length for line segments that are entirely within a threshold value from surface (meters) */
  static const double MAX_SEGMENT_LENGTH_GROUNDED = 100.f;

  /**
  * Threshold value to swap between segment lengths, in meters.  If both ends have altitudes
  * within the threshold value from surface, then the line is subdivided more tightly to
  * reduce collision with surface.
  */
  static const float SUBDIVIDE_BY_GROUND_THRESHOLD = 10.f; // meters altitude

  /** Conversion factor to convert a brightness pref value (0-100) to an ambient light value (from S9) */
  static const float BRIGHTNESS_TO_AMBIENT = 0.022f;
  /** Ambient light source 0 uniform name. */
  static const std::string LIGHT0_AMBIENT_COLOR = "osg_LightSource[0].ambient";

  /** When doing file searches with osgDB, differentiate the search for Windows vs Linux */
#ifdef _WIN32
  static const osgDB::CaseSensitivity DEFAULT_CASE_SENSITIVITY = osgDB::CASE_INSENSITIVE;
#else
  static const osgDB::CaseSensitivity DEFAULT_CASE_SENSITIVITY = osgDB::CASE_SENSITIVE;
#endif

  /**
   * Traversal masks for various first-class data model elements
   */
  enum DisplayMask
  {
    DISPLAY_MASK_NONE               = 0,
    DISPLAY_MASK_PLATFORM           = 1 << 0,
    DISPLAY_MASK_BEAM               = 1 << 1,
    DISPLAY_MASK_GATE               = 1 << 2,
    DISPLAY_MASK_PROJECTOR          = 1 << 3,
    DISPLAY_MASK_LASER              = 1 << 4,
    DISPLAY_MASK_LOB_GROUP          = 1 << 5,
    DISPLAY_MASK_LOCAL_GRID         = 1 << 6,
    DISPLAY_MASK_TRACK_HISTORY      = 1 << 7,
    DISPLAY_MASK_LABEL              = 1 << 8,
    DISPLAY_MASK_PLATFORM_MODEL     = 1 << 9,
    DISPLAY_MASK_GOG                = 1 << 10,
    DISPLAY_MASK_CUSTOM_RENDERING   = 1 << 11,
    DISPLAY_MASK_ALL                = ~0
  };

  /**
   * Clip planes
   */
  enum ClipPlane
  {
    CLIPPLANE_VISIBLE_HORIZON = 0,

    //! GL_CLIP_DISTANCE0 = 0x3000
    CLIPPLANE_VISIBLE_HORIZON_GL_MODE = 0x3000 + CLIPPLANE_VISIBLE_HORIZON
  };

  /**
   * Render bin assignments for data model elements
   */
  enum RenderBinNumber
  {
    // Bin type = BIN_GLOBAL_SIMSDK
    BIN_TERRAIN             = 0,  // terrain renders in bin 0.
    BIN_GOG_FLAT            = 1,  // terrain-clamped GOG
    BIN_ANIMATEDLINE_FLAT   = 1,  // animated lines clamped to terrain
    BIN_RCS                 = 1,  // RCS is drawn at the same time as GOG
    BIN_POST_TERRAIN        = 10, // marker ending terrain-clamped items
    BIN_AZIM_ELEV_TOOL      = 11, // Platform Azim/Elev tool rings and text drawn under entities
    BIN_RANGE_TOOL          = 11,
    BIN_ANIMATEDLINE        = 11,

    // Opaque platform-related graphics that do not require depth sorting or blending
    // Bin type = BIN_GLOBAL_SIMSDK
    BIN_LOCAL_GRID          = 13,
    BIN_TRACK_HISTORY       = 13,
    BIN_LASER               = 13,
    BIN_OPAQUE_BEAM         = 13,
    BIN_OPAQUE_GATE         = 13,
    BIN_OPAQUE_CUSTOM_RENDER = 13,

    // Platform models are general opaque but have some translucent parts.
    // These need to be rendered in traversal order to preserve the alpha
    // components at the end of the mode graph. Later we should explore
    // pre-processing these models to separate the translucent parts for
    // two-pass alpha rendering.
    // Bin type = BIN_TRAVERSAL_ORDER_SIMSDK
    BIN_PLATFORM_MODEL      = 14,

    // Bin #15 is for depth-sorted translucent graphics. Render these in the
    // BIN_TWO_PASS_ALPHA renderbin. All graphics will draw with depth-writing off,
    // then draw a second time to populate the depth buffer.
    // Bin type = BIN_TWO_PASS_ALPHA
    BIN_PLATFORM_IMAGE      = 15,
    BIN_BEAM                = 15,
    BIN_GATE                = 15,
    BIN_PROJECTOR           = 15,
    BIN_CUSTOM_RENDER       = 15,
    BIN_CYLINDER            = 15,
    BIN_RFPROPAGATION       = 15,
    BIN_VAPOR_TRAIL         = 15,

    // Bin type = BIN_GLOBAL_SIMSDK
#ifdef ENABLE_DEPRECATED_SIMDISSDK_API
    // BIN_LABEL is deprecated. Replace all uses with BIN_SCREEN_SPACE_LABEL
    BIN_LABEL               = 35, // Labels must be drawn after other items to avoid blending artifacts
#endif
    BIN_OCEAN               = 98, // Ocean draws late because we needs to be able to see through it

    // Following this are graphics that render with depth-writing OFF
    // Bin type = BIN_GLOBAL_SIMSDK
    BIN_SILVERLINING        = 99,  // SilverLining is automatically drawn at RenderBin 99 (no depth writing)
    BIN_AREA_HIGHLIGHT      = 105,
    BIN_ROCKETBURN          = 106,
    BIN_SCREEN_SPACE_LABEL  = 108, // osgEarth screen-space labels (PlaceNode, LabelNode, etc.)

    BIN_TOP_1               = 110, // use these values for visuals that should be displayed above anything else in the scene
    BIN_TOP_2               = 115,
    BIN_TOP_3               = 120
  };

  /** Almost all SDK items are depth-sorted */
  static const std::string BIN_GLOBAL_SIMSDK = "DepthSortedBin";
  /** Semi-transparent objects (bin #15) render in a two-pass alpha bin */
  static const std::string BIN_TWO_PASS_ALPHA = "TwoPassAlphaRenderBin";
  /** Platforms and some HUD elements are placed into a traversal order bin */
  static const std::string BIN_TRAVERSAL_ORDER_SIMSDK = "TraversalOrderBin";

  /**
   * Uniform name for the current scene rendering stage. This uniform is initialized high
   * in the scene graph, and can be set to unique values on lower nodes so that shaders can
   * be aware what part of the scene is being rendered while the shader is running. For
   * an example, look at PlatformModel.
   */
  static const std::string SCENE_RENDER_STAGE_UNIFORM = "sceneRenderStage";
  /** Global scene is rendering */
  static const int SCENE_RENDER_STAGE_GLOBAL = 0;
  /** Scene is rendering a platform model */
  static const int SCENE_RENDER_STAGE_PLATFORM_MODEL = 1001;

} // namespace simVis

#endif // SIMVIS_CONSTANTS_H

