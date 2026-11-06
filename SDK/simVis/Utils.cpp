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
#include <algorithm>
#include <string_view>
#include "osg/Billboard"
#include "osg/BlendFunc"
#include "osg/CullFace"
#include "osg/Depth"
#include "osg/Geode"
#include "osg/Geometry"
#include "osg/LineSegment"
#include "osg/Math"
#include "osg/MatrixTransform"
#include "osg/NodeVisitor"
#include "osg/PositionAttitudeTransform"
#include "osgAnimation/BasicAnimationManager"
#include "osgDB/FileNameUtils"
#include "osgDB/Registry"
#include "osgSim/DOFTransform"
#include "osgUtil/RenderBin"
#include "osgUtil/MeshOptimizers"
#include "osgViewer/ViewerEventHandlers"

#include "osgEarth/AnnotationUtils"
#include "osgEarth/Capabilities"
#include "osgEarth/CullingUtils"
#include "osgEarth/Lighting"
#include "osgEarth/LineDrawable"
#include "osgEarth/MapNode"
#include "osgEarth/MeshSubdivider"
#include "osgEarth/Terrain"
#include "osgEarth/Utils"
#include "osgEarth/VirtualProgram"

//#define USE_SIMCORE_CALC_MATH

#ifdef USE_SIMCORE_CALC_MATH
#include "simCore/Calc/Math.h"
#endif

#include "simNotify/Notify.h"
#include "simCore/Calc/Angle.h"
#include "simCore/Calc/Calculations.h"
#include "simCore/Calc/CoordinateConverter.h"
#include "simCore/String/FilePatterns.h"
#include "simCore/String/Format.h"
#include "simVis/AlphaTest.h"
#include "simVis/Constants.h"
#include "simVis/DevicePixelRatioUtils.h"
#include "simVis/DisableDepthOnAlpha.h"
#include "simVis/PlatformModel.h"
#include "simVis/Registry.h"
#include "simVis/Utils.h"

namespace
{

/** White icon with 4 arrow heads for dragging or translation */
constexpr unsigned char cursorTranslatePng[] = {
  0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a, 0x00, 0x00, 0x00, 0x0d,
  0x49, 0x48, 0x44, 0x52, 0x00, 0x00, 0x00, 0x20, 0x00, 0x00, 0x00, 0x20,
  0x08, 0x04, 0x00, 0x00, 0x00, 0xd9, 0x73, 0xb2, 0x7f, 0x00, 0x00, 0x00,
  0x20, 0x63, 0x48, 0x52, 0x4d, 0x00, 0x00, 0x7a, 0x26, 0x00, 0x00, 0x80,
  0x84, 0x00, 0x00, 0xfa, 0x00, 0x00, 0x00, 0x80, 0xe8, 0x00, 0x00, 0x75,
  0x30, 0x00, 0x00, 0xea, 0x60, 0x00, 0x00, 0x3a, 0x98, 0x00, 0x00, 0x17,
  0x70, 0x9c, 0xba, 0x51, 0x3c, 0x00, 0x00, 0x00, 0x02, 0x62, 0x4b, 0x47,
  0x44, 0x00, 0xff, 0x87, 0x8f, 0xcc, 0xbf, 0x00, 0x00, 0x00, 0x07, 0x74,
  0x49, 0x4d, 0x45, 0x07, 0xea, 0x04, 0x07, 0x14, 0x13, 0x21, 0x25, 0xf5,
  0x56, 0x5d, 0x00, 0x00, 0x00, 0xd6, 0x49, 0x44, 0x41, 0x54, 0x48, 0xc7,
  0xad, 0x95, 0xdd, 0x11, 0x84, 0x20, 0x10, 0x83, 0xc3, 0xcd, 0xf0, 0x8c,
  0x25, 0x70, 0x4d, 0x58, 0x88, 0xbd, 0x58, 0x8e, 0x15, 0x71, 0x3d, 0x7d,
  0xf7, 0xe0, 0xa9, 0xa7, 0x80, 0x22, 0x98, 0x37, 0x7e, 0x92, 0x61, 0xb2,
  0x61, 0x57, 0x3a, 0x05, 0x0e, 0x70, 0xaa, 0x05, 0x96, 0x00, 0x04, 0x6c,
  0x1d, 0xdd, 0x30, 0x31, 0x63, 0xc2, 0xd4, 0x08, 0x8c, 0x6c, 0x18, 0xef,
  0xd3, 0x07, 0xf6, 0x18, 0xee, 0xd1, 0x7b, 0x62, 0xf4, 0xe5, 0x74, 0x4f,
  0x1a, 0x3e, 0xbe, 0x9b, 0x34, 0x07, 0x72, 0xd2, 0xc6, 0x14, 0x09, 0x1c,
  0x85, 0xcc, 0xc9, 0xad, 0xd7, 0x6d, 0x77, 0xcf, 0x04, 0xf0, 0xf9, 0xc7,
  0x6f, 0xaf, 0x4a, 0x39, 0x31, 0x1f, 0xf5, 0xb0, 0x17, 0x58, 0xbc, 0x8b,
  0xf6, 0x52, 0xf5, 0x58, 0xea, 0x5e, 0x24, 0x70, 0x4c, 0x05, 0x66, 0x4b,
  0x5d, 0xa1, 0x00, 0x8c, 0x6b, 0xbc, 0xb1, 0x6b, 0xe6, 0xef, 0x61, 0xc2,
  0x4a, 0xc2, 0x11, 0xaa, 0xe8, 0x00, 0x01, 0x67, 0xae, 0x7d, 0xbf, 0x2a,
  0x63, 0xa7, 0x4f, 0x35, 0xfb, 0xa3, 0x2e, 0xf2, 0xa0, 0xd8, 0xc4, 0xc5,
  0x83, 0x07, 0xaa, 0xf0, 0x40, 0x0e, 0x7e, 0x47, 0x6d, 0x49, 0x94, 0xe2,
  0xbf, 0x90, 0x11, 0xf0, 0xff, 0xeb, 0xe6, 0xef, 0xdc, 0xdc, 0x50, 0xd2,
  0xfd, 0xe0, 0x9d, 0xe1, 0xe7, 0xf6, 0x13, 0x6f, 0x68, 0x6b, 0xaa, 0x52,
  0x73, 0x5b, 0x97, 0x9a, 0x07, 0xcb, 0x03, 0xa3, 0xad, 0x79, 0xb8, 0x4a,
  0x25, 0xe3, 0xfd, 0x0b, 0x44, 0x94, 0xed, 0x21, 0x6d, 0x3f, 0x1d, 0x0c,
  0x00, 0x00, 0x00, 0x00, 0x49, 0x45, 0x4e, 0x44, 0xae, 0x42, 0x60, 0x82
};

/** White circular arrow icon for rotation */
constexpr unsigned char cursorRotatePng[] = {
  0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a, 0x00, 0x00, 0x00, 0x0d,
  0x49, 0x48, 0x44, 0x52, 0x00, 0x00, 0x00, 0x20, 0x00, 0x00, 0x00, 0x20,
  0x08, 0x04, 0x00, 0x00, 0x00, 0xd9, 0x73, 0xb2, 0x7f, 0x00, 0x00, 0x00,
  0x20, 0x63, 0x48, 0x52, 0x4d, 0x00, 0x00, 0x7a, 0x26, 0x00, 0x00, 0x80,
  0x84, 0x00, 0x00, 0xfa, 0x00, 0x00, 0x00, 0x80, 0xe8, 0x00, 0x00, 0x75,
  0x30, 0x00, 0x00, 0xea, 0x60, 0x00, 0x00, 0x3a, 0x98, 0x00, 0x00, 0x17,
  0x70, 0x9c, 0xba, 0x51, 0x3c, 0x00, 0x00, 0x00, 0x02, 0x62, 0x4b, 0x47,
  0x44, 0x00, 0xff, 0x87, 0x8f, 0xcc, 0xbf, 0x00, 0x00, 0x00, 0x07, 0x74,
  0x49, 0x4d, 0x45, 0x07, 0xea, 0x04, 0x07, 0x14, 0x13, 0x32, 0xa1, 0x4b,
  0x17, 0x83, 0x00, 0x00, 0x01, 0x43, 0x49, 0x44, 0x41, 0x54, 0x48, 0xc7,
  0xc5, 0x54, 0xbb, 0x4e, 0xc3, 0x40, 0x10, 0x9c, 0x03, 0xd1, 0x38, 0x29,
  0xc0, 0x34, 0x49, 0x61, 0x53, 0x87, 0x0f, 0xa0, 0xe1, 0x51, 0x06, 0x09,
  0x28, 0x42, 0x1b, 0x41, 0x85, 0xcc, 0x7f, 0x04, 0xf1, 0x19, 0x20, 0xa5,
  0x80, 0x1a, 0x1a, 0xfe, 0x85, 0x82, 0x10, 0x89, 0x26, 0x0d, 0x05, 0x0d,
  0xf5, 0x50, 0x64, 0xef, 0xb8, 0xb3, 0xcf, 0xbe, 0x8b, 0x9b, 0x4c, 0xb3,
  0xb6, 0x77, 0x67, 0x76, 0xee, 0xe1, 0x05, 0xd6, 0x0d, 0x15, 0x53, 0x44,
  0xd6, 0xe7, 0x36, 0x02, 0xd4, 0x03, 0xb2, 0x89, 0x1e, 0x14, 0x40, 0x12,
  0xc8, 0x5f, 0x87, 0x04, 0xba, 0x8d, 0xd9, 0x67, 0xf5, 0x14, 0xd8, 0x03,
  0x66, 0x18, 0x20, 0xc7, 0x39, 0x46, 0x7e, 0x79, 0xf5, 0x8b, 0x38, 0x70,
  0x93, 0x05, 0xcb, 0x18, 0x44, 0x92, 0x8d, 0x48, 0x9f, 0x9f, 0x16, 0xfd,
  0x6a, 0x45, 0x3a, 0x00, 0x30, 0xe1, 0x4c, 0xe8, 0x1f, 0x2d, 0xe8, 0xe2,
  0x42, 0x23, 0x5b, 0x7e, 0x09, 0x9d, 0x42, 0x09, 0x6a, 0x81, 0x5b, 0x79,
  0x2c, 0xda, 0x7a, 0xe8, 0x18, 0x0f, 0x51, 0xb7, 0xd8, 0x27, 0xf1, 0x2a,
  0x02, 0xbb, 0x2d, 0x96, 0x00, 0x00, 0x78, 0x93, 0xd8, 0x6b, 0x2b, 0xf0,
  0x25, 0x71, 0xdb, 0x12, 0x10, 0x53, 0xc3, 0xb8, 0x35, 0xd8, 0x2f, 0xae,
  0x83, 0xbd, 0x28, 0x81, 0x5c, 0xe2, 0x4f, 0x55, 0xe0, 0x22, 0x4a, 0xe0,
  0x4c, 0xe2, 0xc2, 0x76, 0xa5, 0xd1, 0x09, 0xfa, 0x2f, 0x1d, 0xa3, 0x76,
  0x30, 0x91, 0x38, 0x0e, 0xf6, 0xd7, 0x15, 0xf7, 0xca, 0xde, 0x0b, 0x66,
  0x46, 0xb7, 0xd7, 0xd8, 0xff, 0xff, 0x2a, 0xe7, 0xe5, 0xd4, 0x83, 0xfe,
  0x4d, 0xea, 0x97, 0xc1, 0x84, 0x73, 0xa9, 0x9a, 0x56, 0x93, 0xa9, 0xd1,
  0x9e, 0xb3, 0x5f, 0xd3, 0x7d, 0x66, 0x6a, 0x52, 0x5f, 0xc1, 0xa1, 0xf5,
  0xb7, 0x17, 0xdc, 0x72, 0x72, 0xca, 0x19, 0x28, 0xc7, 0x75, 0x16, 0x47,
  0xce, 0xc4, 0x79, 0xe1, 0x0d, 0x87, 0x3c, 0x65, 0x61, 0x6e, 0xff, 0x12,
  0x97, 0x4d, 0x9b, 0x74, 0xc2, 0x10, 0x8e, 0x42, 0xe7, 0x9c, 0x72, 0x5a,
  0x4b, 0x7e, 0xf4, 0xae, 0xdd, 0x23, 0x92, 0xf3, 0xae, 0x42, 0x9e, 0xe8,
  0x19, 0xe4, 0xa2, 0x71, 0x28, 0x70, 0x07, 0xfb, 0x50, 0xf8, 0x56, 0xef,
  0x51, 0x7d, 0xd7, 0x84, 0x3f, 0x53, 0xf0, 0x51, 0x09, 0xaa, 0x39, 0x3a,
  0x15, 0x00, 0x00, 0x00, 0x00, 0x49, 0x45, 0x4e, 0x44, 0xae, 0x42, 0x60,
  0x82
};

/** White double-headed arrow icon for rotation, from upper left to lower right */
unsigned char cursorScaleUlLrPng[] = {
  0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a, 0x00, 0x00, 0x00, 0x0d,
  0x49, 0x48, 0x44, 0x52, 0x00, 0x00, 0x00, 0x20, 0x00, 0x00, 0x00, 0x20,
  0x08, 0x06, 0x00, 0x00, 0x00, 0x73, 0x7a, 0x7a, 0xf4, 0x00, 0x00, 0x00,
  0x01, 0x73, 0x52, 0x47, 0x42, 0x00, 0xae, 0xce, 0x1c, 0xe9, 0x00, 0x00,
  0x00, 0x04, 0x67, 0x41, 0x4d, 0x41, 0x00, 0x00, 0xb1, 0x8f, 0x0b, 0xfc,
  0x61, 0x05, 0x00, 0x00, 0x00, 0x09, 0x70, 0x48, 0x59, 0x73, 0x00, 0x00,
  0x0e, 0xc3, 0x00, 0x00, 0x0e, 0xc3, 0x01, 0xc7, 0x6f, 0xa8, 0x64, 0x00,
  0x00, 0x00, 0x19, 0x74, 0x45, 0x58, 0x74, 0x53, 0x6f, 0x66, 0x74, 0x77,
  0x61, 0x72, 0x65, 0x00, 0x50, 0x61, 0x69, 0x6e, 0x74, 0x2e, 0x4e, 0x45,
  0x54, 0x20, 0x35, 0x2e, 0x31, 0x2e, 0x31, 0x31, 0x8a, 0x08, 0x16, 0xce,
  0x00, 0x00, 0x00, 0xb8, 0x65, 0x58, 0x49, 0x66, 0x49, 0x49, 0x2a, 0x00,
  0x08, 0x00, 0x00, 0x00, 0x05, 0x00, 0x1a, 0x01, 0x05, 0x00, 0x01, 0x00,
  0x00, 0x00, 0x4a, 0x00, 0x00, 0x00, 0x1b, 0x01, 0x05, 0x00, 0x01, 0x00,
  0x00, 0x00, 0x52, 0x00, 0x00, 0x00, 0x28, 0x01, 0x03, 0x00, 0x01, 0x00,
  0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x31, 0x01, 0x02, 0x00, 0x11, 0x00,
  0x00, 0x00, 0x5a, 0x00, 0x00, 0x00, 0x69, 0x87, 0x04, 0x00, 0x01, 0x00,
  0x00, 0x00, 0x6c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x60, 0x00,
  0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x60, 0x00, 0x00, 0x00, 0x01, 0x00,
  0x00, 0x00, 0x50, 0x61, 0x69, 0x6e, 0x74, 0x2e, 0x4e, 0x45, 0x54, 0x20,
  0x35, 0x2e, 0x31, 0x2e, 0x31, 0x31, 0x00, 0x00, 0x03, 0x00, 0x00, 0x90,
  0x07, 0x00, 0x04, 0x00, 0x00, 0x00, 0x30, 0x32, 0x33, 0x30, 0x01, 0xa0,
  0x03, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x05, 0xa0,
  0x04, 0x00, 0x01, 0x00, 0x00, 0x00, 0x96, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x02, 0x00, 0x01, 0x00, 0x02, 0x00, 0x04, 0x00, 0x00, 0x00,
  0x52, 0x39, 0x38, 0x00, 0x02, 0x00, 0x07, 0x00, 0x04, 0x00, 0x00, 0x00,
  0x30, 0x31, 0x30, 0x30, 0x00, 0x00, 0x00, 0x00, 0x06, 0x35, 0xd4, 0x73,
  0xb2, 0x8f, 0x72, 0x3b, 0x00, 0x00, 0x00, 0xc9, 0x49, 0x44, 0x41, 0x54,
  0x58, 0x47, 0xed, 0x97, 0x41, 0x0e, 0x83, 0x30, 0x0c, 0x04, 0xed, 0x7e,
  0x80, 0x1b, 0xbc, 0x80, 0xff, 0xbf, 0xab, 0xdc, 0xfa, 0x02, 0xf7, 0x12,
  0xa3, 0xb0, 0x25, 0x8d, 0xdd, 0x38, 0x54, 0x48, 0x99, 0x13, 0x5a, 0x64,
  0x76, 0xa4, 0x48, 0xc8, 0x21, 0xfa, 0x33, 0xac, 0x0f, 0x22, 0x22, 0xc7,
  0x57, 0x65, 0x98, 0x79, 0x9f, 0x6b, 0xe5, 0x81, 0x81, 0x81, 0x05, 0x83,
  0x16, 0xbc, 0x02, 0x0b, 0x33, 0x6f, 0x18, 0xb6, 0xe0, 0x11, 0x08, 0x2f,
  0x27, 0x87, 0x40, 0x97, 0x72, 0x72, 0x08, 0x4c, 0x18, 0x84, 0x23, 0x75,
  0x56, 0x9c, 0x09, 0x05, 0xdb, 0x0a, 0xf4, 0x93, 0x80, 0xa2, 0x59, 0x44,
  0x56, 0xc8, 0x94, 0x3e, 0x12, 0x59, 0xc1, 0x9c, 0x65, 0xd7, 0x49, 0xa4,
  0x0f, 0xef, 0xe5, 0x59, 0x7e, 0x9d, 0x44, 0x89, 0x21, 0xa1, 0x0c, 0x09,
  0x65, 0x48, 0x28, 0xb7, 0x95, 0x48, 0x7f, 0x5a, 0xf3, 0x06, 0x56, 0xc5,
  0x23, 0xa1, 0xe5, 0x12, 0x29, 0x40, 0x46, 0x89, 0xbc, 0x5c, 0xa2, 0x05,
  0xa8, 0x22, 0x81, 0xe5, 0xd2, 0x43, 0x80, 0xbe, 0x4b, 0x7c, 0x80, 0xb3,
  0x61, 0x58, 0x25, 0x70, 0x2e, 0x14, 0x8b, 0x04, 0x39, 0x76, 0xc2, 0x5f,
  0x78, 0x61, 0x70, 0x46, 0x17, 0x81, 0xb4, 0x57, 0x3c, 0x31, 0x3f, 0x23,
  0x5c, 0xc0, 0x53, 0x4e, 0xf9, 0xdd, 0x30, 0x0a, 0x3d, 0x5b, 0x0b, 0x91,
  0x77, 0xcc, 0xfb, 0xf2, 0x06, 0x9c, 0xad, 0x97, 0x2b, 0x20, 0x42, 0xb0,
  0x04, 0x00, 0x00, 0x00, 0x00, 0x49, 0x45, 0x4e, 0x44, 0xae, 0x42, 0x60,
  0x82
};

  // NED/ENU swapping matrix:
  // http://www.ecsutton.ece.ufl.edu/ens/handouts/quaternions.pdf
  static const double NED_ENU[3][3] =
  {
    { 0.0, 1.0,  0.0 },
    { 1.0, 0.0,  0.0 },
    { 0.0, 0.0, -1.0 }
  };

  static const osg::Matrixd NWU_ENU(
    0.0, 1.0, 0.0, 0.0,
    -1.0, 0.0, 0.0, 0.0,
    0.0, 0.0, 1.0, 0.0,
    0.0, 0.0, 0.0, 1.0);

  /**
   * Utility visitor that will swap a node's coordinate system.
   */
  struct SwapCoordSys : public osg::NodeVisitor
  {
    osg::Matrixd swapper_;

    explicit SwapCoordSys(const osg::Matrixd& swapper)
      : osg::NodeVisitor(osg::NodeVisitor::TRAVERSE_ALL_CHILDREN),
        swapper_(swapper)
    { }

    void apply(osg::MatrixTransform& xform) override
    {
      xform.setMatrix(xform.getMatrix() * swapper_);
      traverse(xform);
    }

    void apply(osg::PositionAttitudeTransform& xform) override
    {
      xform.setPosition(xform.getPosition() * swapper_);
      xform.setPivotPoint(xform.getPivotPoint() * swapper_);
      traverse(xform);
    }

    void apply(osg::Geode& geode) override
    {
      for (unsigned int i = 0; i < geode.getNumDrawables(); ++i)
      {
        osg::Geometry* geom = geode.getDrawable(i)->asGeometry();
        apply(geom);
      }
      traverse(geode);
    }

    void apply(osg::Geometry* geom)
    {
      osg::Vec3Array* verts = dynamic_cast<osg::Vec3Array*>(geom->getVertexArray());
      if (verts)
        for (unsigned int i = 0; i < verts->size(); ++i)
          (*verts)[i] = (*verts)[i] * swapper_;

      osg::Vec3Array* normals = dynamic_cast<osg::Vec3Array*>(geom->getNormalArray());
      if (normals)
        for (unsigned int i = 0; i < normals->size(); ++i)
          (*normals)[i] = (*normals)[i] * swapper_;
    }

    void apply(osg::Billboard& billboard) override
    {
      osg::Billboard::PositionList& list = billboard.getPositionList();
      for (unsigned int i = 0; i < list.size(); ++i)
      {
        billboard.setPosition(i, list[i] * swapper_);
        billboard.setAxis(billboard.getAxis() * swapper_);
      }
      traverse(billboard);
    }
  };

  // Unscaled line length in meters for Platform line Vectors
  const int BASE_LINE_LENGTH = 50;

  /**
   * Custom render bin that implements a two-pass technique for rendering multiple
   * semi-transparent objects. It draws the entire bin twice: the first time with
   * depth-buffer writes turned off to enable full translucent blending; the second
   * time to populate the depth buffer.
   *
   * Since the bin needs to manage its own state, we have to manually draw the
   * render leaves and skip OSG's default state-tracking RenderBin code.
   *
   * Testing in OSG reveals that the StateSet associated with the render bin is inserted
   * into the render graph very "early," before even the camera's state set.  That means
   * any PROTECTED value later in the scene will override the behavior of the TPA.  This
   * matters for a TPA item because although a leaf node may have TPA set as the render
   * bin, a PROTECTED depth setting between the camera and the leaf node could override
   * the TPA behavior, disrupting the graphics.
   *
   * If you are reading this comment because you're debugging TPA not working, set a
   * breakpoint in the first call to State::apply() after the call here to
   * osgUtil::RenderBin::drawImplementation(), and inspect the _stateStateStack carefully.
   * You should see TPA setting Depth early in the stack; ensure nothing else overrides
   * that depth later with a PROTECTED attribute.
   */
  class TwoPassAlphaRenderBin : public osgUtil::RenderBin
  {
  public:
    TwoPassAlphaRenderBin()
      : osgUtil::RenderBin(SORT_BACK_TO_FRONT),
        haveInit_(false)
    {
      setName(simVis::BIN_TWO_PASS_ALPHA);
      setStateSet(nullptr);

      // Note! We do not protect the depth settings here, because this then allows us to
      // disable the depth buffer at a higher level (e.g. when enabling Overhead mode).
      const osg::StateAttribute::GLModeValue overrideOn = osg::StateAttribute::ON | osg::StateAttribute::OVERRIDE;
      const osg::StateAttribute::GLModeValue overrideProtectedOn = overrideOn | osg::StateAttribute::PROTECTED;

      pass1_ = new osg::StateSet();
      pass1_->setAttributeAndModes(new osg::Depth(osg::Depth::LEQUAL, 0, 1, false), overrideOn);
      pass1_->setAttributeAndModes(new osg::BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA), overrideProtectedOn);

      pass2_ = new osg::StateSet();
      pass2_->setAttributeAndModes(new osg::Depth(osg::Depth::LEQUAL, 0, 1, true), overrideOn);
      pass2_->setAttributeAndModes(new osg::ColorMask(false, false, false, false), overrideProtectedOn);
    }

    TwoPassAlphaRenderBin(const TwoPassAlphaRenderBin& rhs, const osg::CopyOp& copy)
      : osgUtil::RenderBin(rhs, copy),
        pass1_(rhs.pass1_),
        pass2_(rhs.pass2_),
        haveInit_(rhs.haveInit_)
    {
      //nop
    }

    osg::Object* clone(const osg::CopyOp& copyop) const override
    {
      return new TwoPassAlphaRenderBin(*this, copyop);
    }

    // Draw the same geometry twice, once for each pass.
    // We ignore the incoming "previous" leaf since we are handling state changes
    // manually in this bin.
    void drawImplementation(osg::RenderInfo& ri, osgUtil::RenderLeaf*& previous) override
    {
      // Initialize the alpha test, which cannot be done in the constructor due to static
      // initialization conflicts with its use of osgEarth::Registry::capabilities()
      if (!haveInit_)
      {
        haveInit_ = true;
        simVis::AlphaTest::setValues(pass2_.get(), 0.05f, osg::StateAttribute::ON |
          osg::StateAttribute::PROTECTED | osg::StateAttribute::OVERRIDE);
      }

      // Create a copy of the state set stack so we can fix the internal stack after first drawImplementation()
      osgUtil::RenderLeaf* oldPrevious = previous;

      // Render once with the first state set.  Note that the state set is inserted into the
      // state set stack relatively early -- probably earlier than you expect -- and therefore
      // later PROTECTED elements can override the TPA state.
      const osg::State::StateSetStack previousStateStack = ri.getState()->getStateSetStack();
      setStateSet(pass1_.get());
      osgUtil::RenderBin::drawImplementation(ri, previous);

      // Get back to where we were at the start of this method, backing out state changes
      migrateState_(*ri.getState(), previousStateStack);
      previous = oldPrevious;

      // Now do the second pass with the original values but with second set of state values
      setStateSet(pass2_.get());
      osgUtil::RenderBin::drawImplementation(ri, previous);
    }

  private:
    /**
     * Given a current state, migrates its state stack backwards and forwards to get to the state
     * provided.  This algorithm does the following:
     *   - Pop the current state until it's the same size or smaller
     *   - Find the first item in state that doesn't match the to-state-stack
     *   - Pop off items from current state until it's down to the common ancestor
     *   - Push on all remaining items from the to-state-stack
     */
    void migrateState_(osg::State& state, const osg::State::StateSetStack& toStateStack) const
    {
      // Pop off states from the current, until it matches incoming size
      state.popStateSetStackToSize(toStateStack.size());
      // State's size is now less or equal to the size requested.  If less or equal, we're OK
      assert(state.getStateSetStackSize() <= toStateStack.size());

      // Figure out the first mismatching state
      unsigned int mismatchIndex = 0;
      for (mismatchIndex = 0; mismatchIndex < state.getStateSetStackSize(); ++mismatchIndex)
      {
        if (state.getStateSetStack()[mismatchIndex] != toStateStack[mismatchIndex])
          break;
      }
      // Pop off anything at or past the mismatch
      state.popStateSetStackToSize(mismatchIndex);
      // Assert failure means that the popStateSetStackToSize() isn't doing what is advertised
      assert(state.getStateSetStackSize() == mismatchIndex);

      // Push on the states from the original until we're matching again
      for (; mismatchIndex < toStateStack.size(); ++mismatchIndex)
        state.pushStateSet(toStateStack[mismatchIndex]);
      // Assert failure means that the pushStateSet() isn't doing what is advertised
      assert(state.getStateSetStackSize() == toStateStack.size());
    }

    osg::ref_ptr<osg::StateSet> pass1_;
    osg::ref_ptr<osg::StateSet> pass2_;
    bool haveInit_;
  };

  /** the actual registration. */
  extern "C" void osgEarth_BIN_TWO_PASS_ALPHA(void) {}
  static osgEarth::osgEarthRegisterRenderBinProxy<TwoPassAlphaRenderBin> s_regbin(simVis::BIN_TWO_PASS_ALPHA);
}

namespace simVis
{

bool getLighting(osg::StateSet* stateset, osg::StateAttribute::OverrideValue& out_value)
{
  if (!stateset)
    return false;
  auto* definePair = stateset->getDefinePair(OE_LIGHTING_DEFINE);
  if (!definePair)
    return false;
  out_value = definePair->second;
  return out_value != osg::StateAttribute::INHERIT;
}


void setLighting(osg::StateSet* stateset, osg::StateAttribute::GLModeValue value)
{
  if (stateset)
  {
    stateset->setDefine(OE_LIGHTING_DEFINE, value);
#ifdef OSG_GL_FIXED_FUNCTION_AVAILABLE
    // GL_LIGHTING is deprecated in GL CORE builds
    stateset->setMode(GL_LIGHTING, value);
#endif
  }
}

void setLightingToInherit(osg::StateSet* stateset)
{
  // (There's no method yet to query the name, so we just need to use the
  // internal name directly. At some point I will add a method to osgEarth
  // to properly query the name instead. -gw)
  if (stateset)
  {
    stateset->removeDefine(OE_LIGHTING_DEFINE);
    stateset->removeMode(GL_LIGHTING);
  }
}

void fixTextureForGlCoreProfile(osg::Texture* texture)
{
  if (!texture)
    return;

  // No change is required if we're not supporting core profile
#ifndef OSG_GL_FIXED_FUNCTION_AVAILABLE
  for (unsigned int k = 0; k < texture->getNumImages(); ++k)
  {
    // Get a pointer to the image, continuing if none
    osg::Image* image = texture->getImage(k);
    if (!image)
      continue;

    // Detect the image's pixel format, changing it out for a GL3-compatible one, fixing swizzle
    if (image->getPixelFormat() == GL_LUMINANCE || image->getPixelFormat() == GL_RED)
    {
      image->setPixelFormat(GL_RED);
      texture->setSwizzle(osg::Vec4i(GL_RED, GL_RED, GL_RED, GL_ONE));
    }
    else if (image->getPixelFormat() == GL_LUMINANCE_ALPHA || image->getPixelFormat() == GL_RG)
    {
      image->setPixelFormat(GL_RG);
      texture->setSwizzle(osg::Vec4i(GL_RED, GL_RED, GL_RED, GL_GREEN));
    }
  }
#endif
}

void convertNWUtoENU(osg::Node* node)
{
  if (node)
  {
    SwapCoordSys swap(NWU_ENU);
    node->accept(swap);
  }
}


bool isImageFile(const std::string& location)
{
  std::string ext = osgDB::getLowerCaseFileExtension(location);
  if (!ext.empty())
  {
    // first check known model format extensions
    if (simCore::SIMDIS_MODEL_FILE_PATTERNS_SET.contains(ext))
      return false;

    // video icons
    if (simCore::SIMDIS_VIDEO_ICON_PATTERS_SET.contains(ext))
      return true;

    // image files
    if (simCore::SIMDIS_IMAGE_FILE_PATTERNS_SET.contains(ext))
      return true;

    // something else; so check for rw support.
    osg::ref_ptr<osgDB::ReaderWriter> rw = osgDB::Registry::instance()->getReaderWriterForExtension(ext);
    if (rw.valid())
    {
      unsigned int features = static_cast<unsigned>(rw->supportedFeatures());
      if ((features & osgDB::ReaderWriter::FEATURE_READ_IMAGE) != 0)
      {
        return true;
      }
    }
  }
  return false;
}

osgEarth::UnitsType convertUnitsToOsgEarth(const simData::DistanceUnits& input)
{
    return
        input == simData::DistanceUnits::UNITS_CENTIMETERS    ? osgEarth::Units::CENTIMETERS :
        input == simData::DistanceUnits::UNITS_DATAMILES      ? osgEarth::Units::DATA_MILES  :
        input == simData::DistanceUnits::UNITS_FATHOMS        ? osgEarth::Units::FATHOMS :
        input == simData::DistanceUnits::UNITS_FEET           ? osgEarth::Units::FEET :
        input == simData::DistanceUnits::UNITS_INCHES         ? osgEarth::Units::INCHES :
        input == simData::DistanceUnits::UNITS_KILOFEET       ? osgEarth::Units::KILOFEET :
        input == simData::DistanceUnits::UNITS_KILOMETERS     ? osgEarth::Units::KILOMETERS :
        input == simData::DistanceUnits::UNITS_KILOYARDS      ? osgEarth::Units::KILOYARDS :
        input == simData::DistanceUnits::UNITS_METERS         ? osgEarth::Units::METERS :
        input == simData::DistanceUnits::UNITS_MILES          ? osgEarth::Units::MILES :
        input == simData::DistanceUnits::UNITS_MILLIMETERS    ? osgEarth::Units::MILLIMETERS :
        input == simData::DistanceUnits::UNITS_NAUTICAL_MILES ? osgEarth::Units::NAUTICAL_MILES :
        input == simData::DistanceUnits::UNITS_YARDS          ? osgEarth::Units::YARDS :
        osgEarth::UnitsType(); // invalid
}

osgEarth::UnitsType convertUnitsToOsgEarth(const simData::SpeedUnits& input)
{
    return
        input == simData::SpeedUnits::UNITS_METERS_PER_SECOND     ? osgEarth::Units::METERS_PER_SECOND :
        input == simData::SpeedUnits::UNITS_KILOMETERS_PER_HOUR   ? osgEarth::Units::KILOMETERS_PER_HOUR :
        input == simData::SpeedUnits::UNITS_KNOTS                 ? osgEarth::Units::KNOTS :
        input == simData::SpeedUnits::UNITS_MILES_PER_HOUR        ? osgEarth::Units::MILES_PER_HOUR :
        input == simData::SpeedUnits::UNITS_FEET_PER_SECOND       ? osgEarth::Units::FEET_PER_SECOND :
        input == simData::SpeedUnits::UNITS_KILOMETERS_PER_SECOND ? osgEarth::Units::KILOMETERS_PER_SECOND :
        input == simData::SpeedUnits::UNITS_DATAMILES_PER_HOUR    ? osgEarth::Units::DATA_MILES_PER_HOUR :
        input == simData::SpeedUnits::UNITS_YARDS_PER_SECOND      ? osgEarth::Units::YARDS_PER_SECOND :
        osgEarth::UnitsType(); // invalid
}

void iconAlignmentToOffsets(simData::TextAlignment align, const osg::Vec2f& iconDims, osg::Vec2f& outOffsets)
{
  outOffsets.set(0.f, 0.f);
  const float width = iconDims.x();
  const float height = iconDims.y();

  switch (align)
  {
  case simData::TextAlignment::ALIGN_LEFT_TOP:
    outOffsets.x() = width / 2.f;
    outOffsets.y() = -height / 2.f;
    break;
  case simData::TextAlignment::ALIGN_LEFT_CENTER:
    outOffsets.x() = width / 2.f;
    break;
  case simData::TextAlignment::ALIGN_LEFT_BOTTOM:
    outOffsets.x() = width / 2.f;
    outOffsets.y() = height / 2.f;
    break;
  case simData::TextAlignment::ALIGN_CENTER_TOP:
    outOffsets.y() = -height / 2.f;
    break;
  case simData::TextAlignment::ALIGN_CENTER_CENTER:
    break;
  case simData::TextAlignment::ALIGN_CENTER_BOTTOM:
    outOffsets.y() = height / 2.f;
    break;
  case simData::TextAlignment::ALIGN_RIGHT_TOP:
    outOffsets.x() = -width / 2.f;
    outOffsets.y() = -height / 2.f;
    break;
  case simData::TextAlignment::ALIGN_RIGHT_CENTER:
    outOffsets.x() = -width / 2.f;
    break;
  case simData::TextAlignment::ALIGN_RIGHT_BOTTOM:
    outOffsets.x() = -width / 2.f;
    outOffsets.y() = height / 2.f;
    break;
  }
}

float outlineThickness(simData::TextOutline outline)
{
  switch (outline)
  {
  case simData::TextOutline::TO_NONE:
    return 0;
  case simData::TextOutline::TO_THIN:
    return .04f;
  case simData::TextOutline::TO_THICK:
    return 0.14f;
  }
  return 0;
}

float osgFontSize(float simFontSize)
{
  // When comparing SIMDIS 9 text, considered the standard for text size for SIMDIS applications,
  // the OSG font size was typically about 3/4 the size of a SIMDIS string for the same font and
  // same size.  To convert the SIMDIS font size to OSG, we divide by 3/4 (0.75).
  return simFontSize / 0.75f;
}

float simdisFontSize(float osgFontSize)
{
  // See the discussion above, explaining that OSG fonts are about 3/4 the size of a historic
  // SIMDIS font size.
  return osgFontSize * 0.75f;
}

osgText::Text::BackdropType backdropType(simData::BackdropType type)
{
  switch (type)
  {
  case simData::BackdropType::BDT_SHADOW_BOTTOM_RIGHT:
    return osgText::Text::DROP_SHADOW_BOTTOM_RIGHT;
  case simData::BackdropType::BDT_SHADOW_CENTER_RIGHT:
    return osgText::Text::DROP_SHADOW_CENTER_RIGHT;
  case simData::BackdropType::BDT_SHADOW_TOP_RIGHT:
    return osgText::Text::DROP_SHADOW_TOP_RIGHT;
  case simData::BackdropType::BDT_SHADOW_BOTTOM_CENTER:
    return osgText::Text::DROP_SHADOW_BOTTOM_CENTER;
  case simData::BackdropType::BDT_SHADOW_TOP_CENTER:
    return osgText::Text::DROP_SHADOW_TOP_CENTER;
  case simData::BackdropType::BDT_SHADOW_BOTTOM_LEFT:
    return osgText::Text::DROP_SHADOW_BOTTOM_LEFT;
  case simData::BackdropType::BDT_SHADOW_CENTER_LEFT:
    return osgText::Text::DROP_SHADOW_CENTER_LEFT;
  case simData::BackdropType::BDT_SHADOW_TOP_LEFT:
    return osgText::Text::DROP_SHADOW_TOP_LEFT;
  case simData::BackdropType::BDT_OUTLINE:
    return osgText::Text::OUTLINE;
  case simData::BackdropType::BDT_NONE:
    return osgText::Text::NONE;
  }

  // Return default, which is NONE
  return osgText::Text::NONE;
}

osgText::Text::BackdropImplementation backdropImplementation(simData::BackdropImplementation implementation)
{
  switch (implementation)
  {
  case simData::BackdropImplementation::BDI_POLYGON_OFFSET:
    return osgText::Text::POLYGON_OFFSET;
  case simData::BackdropImplementation::BDI_NO_DEPTH_BUFFER:
    return osgText::Text::NO_DEPTH_BUFFER;
  case simData::BackdropImplementation::BDI_DEPTH_RANGE:
    return osgText::Text::DEPTH_RANGE;
  case simData::BackdropImplementation::BDI_STENCIL_BUFFER:
    return osgText::Text::STENCIL_BUFFER;
  case simData::BackdropImplementation::BDI_DELAYED_DEPTH_WRITES:
    return osgText::Text::DELAYED_DEPTH_WRITES;
  }

  // Return default, which is POLYGON_OFFSET
  return osgText::Text::POLYGON_OFFSET;
}

void fixStatsHandlerGl2BlockyText(osgViewer::StatsHandler* statsHandler)
{
#if OSG_VERSION_GREATER_OR_EQUAL(3, 4, 1) && defined(OSG_GL_FIXED_FUNCTION_AVAILABLE)
  if (statsHandler && statsHandler->getCamera())
    statsHandler->getCamera()->getOrCreateStateSet()->removeAttribute(osg::StateAttribute::PROGRAM);
#endif
}

bool calculateEarthIntersection(double lat, const osg::Vec3d& ecefStart, const osg::Vec3d& ecefEnd, osg::Vec3d& earthIntersection)
{
  // Use the scaled earth radius at the latitude
  const double earthRadius = simCore::calculateEarthRadius(lat);
  const osg::BoundingSphere earthSphere(osg::Vec3d(), earthRadius);
  osg::ref_ptr<osg::LineSegment> lineSeg = new osg::LineSegment(ecefStart, ecefEnd);
  double ratioFromStartToEnd1 = 0.;
  double ratioFromStartToEnd2 = 0.;
  const bool rv = lineSeg->intersectAndComputeRatios(earthSphere, ratioFromStartToEnd1, ratioFromStartToEnd2);
  if (rv)
  {
    const osg::Vec3d& vector = osg::Vec3d(ecefEnd - ecefStart);
    earthIntersection = ecefStart + (vector * ratioFromStartToEnd1);
  }
  return rv;
}

//--------------------------------------------------------------------------

osg::Quat Math::eulerDegToQuat(double h, double p, double r)
{
  return eulerRadToQuat(simCore::DEG2RAD * h, simCore::DEG2RAD * p, simCore::DEG2RAD * r);
}

osg::Quat Math::eulerRadToQuat(double h, double p, double r)
{
#ifdef USE_SIMCORE_CALC_MATH

  double q[4];
  simCore::d3EulertoQ(simCore::Vec3(h, p, r), q);
  //simCore::d3EulertoQ( simCore::Vec3(h, -r, p), q );
  return osg::Quat(q[3], q[0], q[1], q[2]); //, q[3] );

#else // USE_SIMCORE_CALC_MATH

  // NOTE: OSG coordinate systems are all RIGHT-HANDED.
  // Here we create a series of quaternions based on the simCore
  // semantics for HPR, as detailed below.

  // +H is a "right turn", a right-handed rotation about the -Z axis:
  const osg::Quat azim_q = (!osg::equivalent(h, 0.0)) ? osg::Quat(h, osg::Vec3d(0, 0, -1)) : osg::Quat();

  // +P is "nose up"; a right-handed rotation about the +X axis:
  const osg::Quat pitch_q = (!osg::equivalent(p, 0.0)) ? osg::Quat(p, osg::Vec3d(1, 0, 0)) : osg::Quat();

  // +R is "right wing down", a right-handed rotation about the +Y axis:
  const osg::Quat roll_q = (!osg::equivalent(r, 0.0)) ? osg::Quat(r, osg::Vec3d(0, 1, 0)) : osg::Quat();

  // combine them in the reverse of the desired rotation order:
  // azim-pitch-roll
  return roll_q * pitch_q * azim_q;

#endif // USE_SIMCORE_CALC_MATH
}

osg::Vec3d Math::quatToEulerDeg(const osg::Quat& quat)
{
  const osg::Vec3d& rad = quatToEulerRad(quat);
  return rad * simCore::RAD2DEG;
}

osg::Vec3d Math::quatToEulerRad(const osg::Quat& quat)
{
#ifdef USE_SIMCORE_CALC_MATH

  double q[4];
  q[0] = quat.x(), q[1] = quat.y(), q[2] = quat.z(), q[3] = quat.w();
  simCore::Vec3 hpr_rad;
  simCore::d3QtoEuler(q, &hpr_rad);
  return osg::Vec3d(hpr_rad[0], hpr_rad[1], hpr_rad[2]);

#else // USE_SIMCORE_CALC_MATH

  double h, p, r;

  const osg::Quat& q = quat;
  p = atan2(2*(q.y()*q.z() + q.w()*q.x()), (q.w()*q.w() - q.x()*q.x() - q.y()*q.y() + q.z() * q.z()));
  h = asin(2*q.x()*q.y() + 2*q.z()*q.w());
  r = atan2(2*q.x()*q.w()-2*q.y()*q.z(), 1 - 2*q.x()*q.x() - 2*q.z()*q.z());

  if (osg::equivalent(q.x()*q.y() + q.z() *q.w(), 0.5))
  {
    p = (float)(2 * atan2(q.x(), q.w()));
    r = 0;
  }
  else if (osg::equivalent(q.x()*q.y() + q.z()*q.w(), -0.5))
  {
    p = (float)(-2 * atan2(q.x(), q.w()));
    r = 0;
  }

  return osg::Vec3d(h, p, r);

#endif // USE_SIMCORE_CALC_MATH
}



/**
* Converts a SIMDIS ECEF orientation (psi/theta/phi) into an OSG
* ENU rotation matrix. The SIMDIS d3EulertoQ() method results in a
* NED orientation frame. We want ENU so we have to fix the conversion.
*/
void Math::ecefEulerToEnuRotMatrix(const simCore::Vec3& in, osg::Matrix& out)
{
  // first convert the ECEF orientation to a 3x3 matrix:
  double ned_dcm[3][3];
  simCore::d3EulertoDCM(in, ned_dcm);
  double enu_dcm[3][3];
  simCore::d3MMmult(NED_ENU, ned_dcm, enu_dcm);

  // poke the values into the OSG matrix:
  out.set(
    enu_dcm[0][0], enu_dcm[0][1], enu_dcm[0][2], 0.0,
    enu_dcm[1][0], enu_dcm[1][1], enu_dcm[1][2], 0.0,
    enu_dcm[2][0], enu_dcm[2][1], enu_dcm[2][2], 0.0,
    0.0, 0.0, 0.0, 1.0);
}

/**
* Converts an ENU (OSG style) rotation matrix into SIMDIS
* (NED frame) global Euler angles -- this is the inverse of
* the method ecefEulerToEnuRotMatrix().
*/
void Math::enuRotMatrixToEcefEuler(const osg::Matrix& in, simCore::Vec3& out)
{
  // direction cosine matrix in ENU frame
  double enu_dcm[3][3] = {
    { in(0,0), in(0,1), in(0,2) },
    { in(1,0), in(1,1), in(1,2) },
    { in(2,0), in(2,1), in(2,2) }
  };

  // convert DCM to NED frame:
  double ned_dcm[3][3];
  simCore::d3MMmult(NED_ENU, enu_dcm, ned_dcm);

  // and into Euler angles.
  simCore::d3DCMtoEuler(ned_dcm, out);
}

void Math::clampMatrixOrientation(osg::Matrixd& mat, osg::Vec3d& min_hpr_deg, osg::Vec3d& max_hpr_deg)
{
  const osg::Quat& q = mat.getRotate();
  const osg::Vec3d& hpr_deg = quatToEulerDeg(q);
  double delta[3];
  for (int i = 0; i < 3; i++)
  {
    delta[i] =
      hpr_deg[i] < min_hpr_deg[i] ? hpr_deg[i] - min_hpr_deg[i] :
      hpr_deg[i] > max_hpr_deg[i] ? max_hpr_deg[i] - hpr_deg[i] :
      0.0;
  }
  if (delta[0] != 0.0 || delta[1] != 0.0 || delta[2] != 0.0)
    mat.postMultRotate(eulerDegToQuat(osg::Vec3d(delta[0], delta[1], delta[2])));
}

osg::Vec3d Math::ecefEarthPoint(const simCore::Vec3& ecefPos, const osg::Matrixd& world2local)
{
  std::optional<simCore::Vec3> llaPosOpt = simCore::CoordinateConverter::convertEcefToGeodeticPos(ecefPos);
  if (!llaPosOpt)
  {
    SIM_ERROR << "Failed to generate ECEF earth point, Coordinate conversion failed: " << __LINE__ << std::endl;
    assert(false); // can only fail if ecefPos not in ECEF
    return osg::Vec3d();
  }
  const double cosLon = cos(llaPosOpt->lon());
  const double cosLat = cos(llaPosOpt->lat());
  const double sinLon = sin(llaPosOpt->lon());
  const double sinLat = sin(llaPosOpt->lat());
  osg::Vec3d up(cosLon*cosLat, sinLon*cosLat, sinLat);
  up.normalize();
  return (osg::Vec3d(ecefPos.x(), ecefPos.y(), ecefPos.z()) - up*llaPosOpt->alt()) * world2local;
}

osg::Vec4f ColorUtils::RgbaToVec4(unsigned int color)
{
  // Convert 0xRRGGBBAA to (R, G, B, A)
  return osg::Vec4f(static_cast<double>((color >> 24) & 0xFF) / 255.0,
      static_cast<double>((color >> 16) & 0xFF) / 255.0,
      static_cast<double>((color >> 8) & 0xFF) / 255.0,
      static_cast<double>(color & 0xFF) / 255.0);
}

ColorUtils::ColorUtils(float gainAlpha)
{
  gainThresholdColorMap_[120]  = osg::Vec4(1.0f, 0.0f, 0.0f, gainAlpha); //0x800000FF;
  gainThresholdColorMap_[100]  = osg::Vec4(1.0f, 1.0f, 0.0f, gainAlpha); //0x8000FFFF;
  gainThresholdColorMap_[80]   = osg::Vec4(1.0f, 0.0f, 1.0f, gainAlpha); //0x80FF00FF;
  gainThresholdColorMap_[60]   = osg::Vec4(0.0f, 0.0f, 1.0f, gainAlpha); //0x80FF0000;
  gainThresholdColorMap_[40]   = osg::Vec4(0.0f, 1.0f, 0.0f, gainAlpha); //0x8000FF00;
  gainThresholdColorMap_[20]   = osg::Vec4(1.0f, 0.5f, 0.0f, gainAlpha); //0x800080FF;
  gainThresholdColorMap_[0]    = osg::Vec4(0.0f, 0.5f, 0.5f, gainAlpha); //0x80808000;
  gainThresholdColorMap_[-20]  = osg::Vec4(0.0f, 0.5f, 0.0f, gainAlpha); //0x80008000;
  gainThresholdColorMap_[-40]  = osg::Vec4(0.0f, 0.0f, 0.5f, gainAlpha); //0x80800000;
  gainThresholdColorMap_[-60]  = osg::Vec4(0.75f, 0.75f, 0.75f, gainAlpha); //0x80C0C0C0;
  gainThresholdColorMap_[-80]  = osg::Vec4(0.0f, 1.0f, 1.0f, gainAlpha); //0x80FFFF00;
  gainThresholdColorMap_[-100] = osg::Vec4(0.5f, 0.0f, 0.5f, gainAlpha); //0x80800080;
}

void ColorUtils::GainThresholdColor(int gain, osg::Vec4f &color, float alpha)
{
  if (gain > 100)
    color.set(1.0f, 0.0f, 0.0f, alpha); //0x800000FF;
  else if (gain > 80)
    color.set(1.0f, 1.0f, 0.0f, alpha); //0x8000FFFF;
  else if (gain > 60)
    color.set(1.0f, 0.0f, 1.0f, alpha); //0x80FF00FF;
  else if (gain > 40)
    color.set(0.0f, 0.0f, 1.0f, alpha); //0x80FF0000;
  else if (gain > 20)
    color.set(0.0f, 1.0f, 0.0f, alpha); //0x8000FF00;
  else if (gain > 0)
    color.set(1.0f, 0.5f, 0.0f, alpha); //0x800080FF;
  else if (gain > -20)
    color.set(0.0f, 0.5f, 0.5f, alpha); //0x80808000;
  else if (gain > -40)
    color.set(0.0f, 0.5f, 0.0f, alpha); //0x80008000;
  else if (gain > -60)
    color.set(0.0f, 0.0f, 0.5f, alpha); //0x80800000;
  else if (gain > -80)
    color.set(0.75f, 0.75f, 0.75f, alpha); //0x80C0C0C0;
  else if (gain > -100)
    color.set(0.0f, 1.0f, 1.0f, alpha); //0x80FFFF00;
  else
    color.set(0.5f, 0.0f, 0.5f, alpha); //0x80800080;
}

const osg::Vec4f& ColorUtils::GainThresholdColor(int gain)
{
  if (gain > 100) return gainThresholdColorMap_[120];

  ColorMap::const_iterator iter = gainThresholdColorMap_.lower_bound(gain);
  if (iter != gainThresholdColorMap_.end())
    return iter->second;

  return gainThresholdColorMap_[-100];
}

bool convertCoordToGeoPoint(const simCore::Coordinate& input, osgEarth::GeoPoint& output, const osgEarth::SpatialReference* srs)
{
  if (srs && input.coordinateSystem() == simCore::COORD_SYS_ECEF)
  {
    std::optional<simCore::Vec3> llaPosOpt = simCore::CoordinateConverter::convertEcefToGeodeticPos(input.position());
    if (!llaPosOpt)
    {
      SIM_ERROR << "Cannot convert coordinate to geodetic point, Coordinate conversion failed: " << __LINE__ << std::endl;
      assert(false); // can only fail if input not ecef
      return false;
    }
    output.set(
      srs->getGeographicSRS(),
      osg::RadiansToDegrees(llaPosOpt->lon()),
      osg::RadiansToDegrees(llaPosOpt->lat()),
      llaPosOpt->alt(),
      osgEarth::ALTMODE_ABSOLUTE);

    return true;
  }

  else if (srs && input.coordinateSystem() == simCore::COORD_SYS_LLA)
  {
    output.set(
      srs->getGeographicSRS(),
      osg::RadiansToDegrees(input.lon()),
      osg::RadiansToDegrees(input.lat()),
      input.alt(),
      osgEarth::ALTMODE_ABSOLUTE);

    return true;
  }

  return false;
}

bool convertGeoPointToCoord(const osgEarth::GeoPoint& input, simCore::Coordinate& out_coord, osgEarth::MapNode* mapNode)
{
  // can't convert a relative-Z point without the mapNode.
  if (input.altitudeMode() == osgEarth::ALTMODE_RELATIVE && !mapNode)
    return false;

  // convert to absolute Z
  osgEarth::GeoPoint absInput = input;
  absInput.makeAbsolute(mapNode->getTerrain());

  // convert to lat/long if necessary:
  if (!absInput.getSRS()->isGeographic())
  {
    if (!absInput.transform(absInput.getSRS()->getGeographicSRS(), absInput))
      return false;
  }

  out_coord = simCore::Coordinate(
    simCore::COORD_SYS_LLA,
    simCore::Vec3(absInput.y() * simCore::DEG2RAD, absInput.x() * simCore::DEG2RAD, absInput.alt()));

  return true;
}


osg::Image* makeBrokenImage(int size)
{
  osg::Image* image = new osg::Image();

  int edge = size - 1; // used to center the x
  image->allocateImage(size, size, 1, GL_RGBA, GL_UNSIGNED_BYTE);
  for (int s=0; s < image->s(); ++s)
  {
    for (int t=0; t < image->t(); ++t)
    {
      *((unsigned*)image->data(s, t)) = (s == t || s == static_cast<int>(edge-t)) ? 0xff0000ff : 0x4fffffff;
    }
  }

  return image;
}

osg::ref_ptr<osg::Node> createSphere(float r, const osg::Vec4& color, float maxAngle)
{
  osg::Geometry* geom = new osg::Geometry();
  geom->setUseVertexBufferObjects(true);

  osg::Vec3Array* v = new osg::Vec3Array();
  v->reserve(6);
  v->push_back(osg::Vec3(0, 0, r)); // top
  v->push_back(osg::Vec3(0, 0, -r)); // bottom
  v->push_back(osg::Vec3(-r, 0, 0)); // left
  v->push_back(osg::Vec3(r, 0, 0)); // right
  v->push_back(osg::Vec3(0, r, 0)); // back
  v->push_back(osg::Vec3(0, -r, 0)); // front
  geom->setVertexArray(v);
  if (v->getVertexBufferObject())
    v->getVertexBufferObject()->setUsage(GL_STATIC_DRAW_ARB);

  osg::DrawElementsUByte* b = new osg::DrawElementsUByte(GL_TRIANGLES);
  b->reserve(24);
  b->push_back(0); b->push_back(3); b->push_back(4);
  b->push_back(0); b->push_back(4); b->push_back(2);
  b->push_back(0); b->push_back(2); b->push_back(5);
  b->push_back(0); b->push_back(5); b->push_back(3);
  b->push_back(1); b->push_back(3); b->push_back(5);
  b->push_back(1); b->push_back(4); b->push_back(3);
  b->push_back(1); b->push_back(2); b->push_back(4);
  b->push_back(1); b->push_back(5); b->push_back(2);
  geom->addPrimitiveSet(b);

  osg::Vec3Array* n = new osg::Vec3Array(osg::Array::BIND_PER_VERTEX);
  n->reserve(6);
  n->push_back(osg::Vec3(0, 0, 1));
  n->push_back(osg::Vec3(0, 0, -1));
  n->push_back(osg::Vec3(-1, 0, 0));
  n->push_back(osg::Vec3(1, 0, 0));
  n->push_back(osg::Vec3(0, 1, 0));
  n->push_back(osg::Vec3(0, -1, 0));
  geom->setNormalArray(n);

  osgEarth::MeshSubdivider ms;
  ms.run(*geom, osg::DegreesToRadians(maxAngle), osgEarth::GEOINTERP_GREAT_CIRCLE);

  osg::Vec4Array* c = new osg::Vec4Array(osg::Array::BIND_OVERALL, 1);
  (*c)[0] = color;
  geom->setColorArray(c);

  osg::ref_ptr<osg::Geode> geode = new osg::Geode();
  geode->addDrawable(geom);

  // need 2-pass alpha so you can view it properly from below.
  if (color.a() < 1.0f)
    return osgEarth::AnnotationUtils::installTwoPassAlpha(geode.get());
  return geode;
}

osg::ref_ptr<osg::Node> createHemisphere(float r, const osg::Vec4& color, float maxAngle)
{
  osg::Geometry* geom = new osg::Geometry();
  geom->setUseVertexBufferObjects(true);

  osg::Vec3Array* v = new osg::Vec3Array();
  v->reserve(5);
  v->push_back(osg::Vec3(0, 0, r)); // top
  v->push_back(osg::Vec3(-r, 0, 0)); // left
  v->push_back(osg::Vec3(r, 0, 0)); // right
  v->push_back(osg::Vec3(0, r, 0)); // back
  v->push_back(osg::Vec3(0, -r, 0)); // front
  geom->setVertexArray(v);
  if (v->getVertexBufferObject())
    v->getVertexBufferObject()->setUsage(GL_STATIC_DRAW_ARB);

  osg::DrawElementsUByte* b = new osg::DrawElementsUByte(GL_TRIANGLES);
  b->reserve(12);
  b->push_back(0); b->push_back(2); b->push_back(3);
  b->push_back(0); b->push_back(3); b->push_back(1);
  b->push_back(0); b->push_back(1); b->push_back(4);
  b->push_back(0); b->push_back(4); b->push_back(2);
  geom->addPrimitiveSet(b);

  osg::Vec3Array* n = new osg::Vec3Array(osg::Array::BIND_PER_VERTEX);
  n->reserve(5);
  n->push_back(osg::Vec3(0, 0, 1));
  n->push_back(osg::Vec3(-1, 0, 0));
  n->push_back(osg::Vec3(1, 0, 0));
  n->push_back(osg::Vec3(0, 1, 0));
  n->push_back(osg::Vec3(0, -1, 0));
  geom->setNormalArray(n);

  osgEarth::MeshSubdivider ms;
  ms.run(*geom, osg::DegreesToRadians(maxAngle), osgEarth::GEOINTERP_GREAT_CIRCLE);

  osg::Vec4Array* c = new osg::Vec4Array(osg::Array::BIND_OVERALL, 1);
  (*c)[0] = color;
  geom->setColorArray(c);

  osg::ref_ptr<osg::Geode> geode = new osg::Geode();
  geode->addDrawable(geom);

  // need 2-pass alpha so you can view it properly from below.
  if (color.a() < 1.0f)
    return osgEarth::AnnotationUtils::installTwoPassAlpha(geode.get());
  return geode;
}

osg::ref_ptr<osg::Geometry> createEllipsoidGeometry(float xRadius, float yRadius, float zRadius, const osg::Vec4f& color,
  float maxAngle, float minLat, float maxLat, float minLon, float maxLon, bool genTexCoords)
{
  osg::ref_ptr<osg::Geometry> geom = new osg::Geometry();
  geom->setUseVertexBufferObjects(true);

  const float latSpan = maxLat - minLat;
  const float lonSpan = maxLon - minLon;
  const float aspectRatio = lonSpan / latSpan;
  // Calculate vertical slicing. There are (numSeg+1) points in a vertical slice
  const int latSegments = osg::maximum(6, static_cast<int>(ceil(latSpan / maxAngle)));
  const int numLatPoints = latSegments + 1;
  // Calculate horizontal slicing. There are (numSeg+1) points in a horizontal slice
  const int lonSegments = osg::maximum(3, static_cast<int>(ceil(latSegments * aspectRatio)));
  const int numLonPoints = lonSegments + 1;
  // Calculate the step size for latitude and longitude, from 0 to latSegments or lonSegments, in degrees
  const float latSegmentSize = latSpan / latSegments;
  const float lonSegmentSize = lonSpan / lonSegments;

  osg::Vec3Array* verts = new osg::Vec3Array();
  verts->reserve(numLatPoints * numLonPoints);

  // Create texture coordinates only if needed
  osg::Vec2Array* texCoords = nullptr;
  if (genTexCoords)
  {
    texCoords = new osg::Vec2Array();

    texCoords->reserve(numLatPoints * numLonPoints);
    geom->setTexCoordArray(0, texCoords);
  }

  // Normals are required for shading / lighting
  osg::Vec3Array* normals = new osg::Vec3Array(osg::Array::BIND_PER_VERTEX);
  normals->reserve(numLatPoints * numLonPoints);
  geom->setNormalArray(normals);

  osg::DrawElementsUShort* el = new osg::DrawElementsUShort(GL_TRIANGLES);
  // The last (uppermost) latitude and last longitude do not get a series of draw-elements,
  // they're connected from bottom and left respectively. So reserve fewer draw-elements.
  el->reserve(latSegments * lonSegments * 6);

  // Outer loop goes through latitude, starting at lowest to the top
  for (int y = 0; y < numLatPoints; ++y)
  {
    // Calculates the latitude for this strip in degrees
    const float lat = minLat + latSegmentSize * (float)y;
    // Inner loop goes through longitude, starting left (west)-most to right (east)-most
    for (int x = 0; x < numLonPoints; ++x)
    {
      // Calculate the longitude value for this point
      const float lon = minLon + lonSegmentSize * (float)x;

      // Sin and cos calculations for the point. Offset longitude by 90 degrees so that
      // the "0" texture coordinate starts on the north side.
      const float u = osg::DegreesToRadians(lon - 90.f);
      const float v = osg::DegreesToRadians(lat);
      const float cos_u = cosf(u);
      const float sin_u = sinf(u);
      const float cos_v = cosf(v);
      const float sin_v = sinf(v);

      // Vertex is pushed out by the radius values using sphere/ellipsoid formula
      verts->push_back(osg::Vec3(
        xRadius * cos_u * cos_v,
        yRadius * sin_u * cos_v,
        zRadius * sin_v));

      // Assign texture coordinates, scaled from 0.0 (west, south) to 1.0 (east, north)
      if (genTexCoords)
      {
        const double s = (lon + 180) / 360.0;
        const double t = (lat + 90.0) / 180.0;
        texCoords->push_back(osg::Vec2(s, t));
      }

      // Normal for the angle is simply the coordinate value (relative to 0,0,0) normalized
      normals->push_back(verts->back());
      normals->back().normalize();

      // Use draw-elements array to connect all points into a mesh. Note that the top-most line
      // of latitude does not get any triangles attached with it as the starting point, because
      // the line right below it links up to all those points. The right-most vertical line of
      // longitude also doesn't get triangles for an analogous reason. Triangles for the mesh are
      // created from the bottom-left side (south and west) of the mesh point as we loop through.
      if (y < latSegments && x < lonSegments)
      {
        // X always looks right (though as noted before, right-most x doesn't get any draw-elements)
        const int x_plus_1 = x + 1;
        // Y always looks up (though as noted before, topmost y doesn't get any draw-elements)
        const int y_plus_1 = y + 1;

        // Create the two sets of triangles representing this patch
        el->push_back(y * numLonPoints + x); // lower-left
        el->push_back(y * numLonPoints + x_plus_1); // lower-right
        el->push_back(y_plus_1 * numLonPoints + x); // upper-left
        el->push_back(y * numLonPoints + x_plus_1); // lower-right
        el->push_back(y_plus_1 * numLonPoints + x_plus_1); // upper-right
        el->push_back(y_plus_1 * numLonPoints + x); // upper-left
      }
    }
  }

  osg::Vec4Array* c = new osg::Vec4Array(osg::Array::BIND_OVERALL, 1);
  (*c)[0] = color;
  geom->setColorArray(c);

  geom->setVertexArray(verts);
  geom->addPrimitiveSet(el);

  return geom;
}

osg::ref_ptr<osg::Node> createEllipsoid(float xRadius, float yRadius, float zRadius, const osg::Vec4f& color,
  float maxAngle, float minLat, float maxLat, float minLon, float maxLon)
{
  osg::ref_ptr<osg::Geode> geode = new osg::Geode();
  geode->addDrawable(createEllipsoidGeometry(xRadius, yRadius, zRadius, color, maxAngle, minLat, maxLat, minLon, maxLon));

  if (color.a() < 1.0f)
    geode->getOrCreateStateSet()->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);

  const bool solid = (maxLat - minLat >= 180.0f && maxLon - minLon >= 360.0f);
  if (solid)
    geode->getOrCreateStateSet()->setAttributeAndModes(new osg::CullFace(osg::CullFace::BACK), 1);
  else if (color.a() < 1.0f)
    return osgEarth::AnnotationUtils::installTwoPassAlpha(geode.get());

  return geode;
}

osg::Matrix computeLocalToWorld(const osg::Node* node)
{
  osg::Matrix m;
  if (node)
  {
    const osg::NodePathList nodePaths = node->getParentalNodePaths();
    if (nodePaths.size() > 0)
    {
      m = osg::computeLocalToWorld(nodePaths[0]);
    }
    else
    {
      const osg::Transform* t = dynamic_cast<const osg::Transform*>(node);
      if (t)
      {
        t->computeLocalToWorldMatrix(m, nullptr);
      }
    }
  }
  return m;
}

simCore::Vec3 computeNodeGeodeticPosition(const osg::Node* node)
{
  if (node == nullptr)
    return simCore::Vec3();
  const osg::Vec3d& ecefPos = computeLocalToWorld(node).getTrans();
  std::optional<simCore::Vec3> llaPosOpt = simCore::CoordinateConverter::convertEcefToGeodeticPos(simCore::Vec3(ecefPos.x(), ecefPos.y(), ecefPos.z()));
  if (!llaPosOpt)
  {
    SIM_ERROR << "Cannot compute node geodetic position, Coordinate conversion failed: " << __LINE__ << std::endl;
    assert(false); // Cannot fail unless ecefPos not in ECEF
    return simCore::Vec3();
  }
  return *llaPosOpt;
}


bool VectorScaling::fieldsChanged(const simData::PlatformPrefs& lastPrefs, const simData::PlatformPrefs& newPrefs)
{
  return PB_FIELD_CHANGED(&lastPrefs, &newPrefs, dynamicscale) ||
    PB_FIELD_CHANGED(&lastPrefs, &newPrefs, axisscale);
}

osg::Vec3f VectorScaling::boundingBoxSize(const osg::BoundingBoxf& bbox)
{
  return osg::Vec3f(fabs(bbox.xMax() - bbox.xMin()),
    fabs(bbox.yMax() - bbox.yMin()),
    fabs(bbox.zMax() - bbox.zMin()));
}

float VectorScaling::boundingBoxMaxDimension(const osg::BoundingBoxf& bbox)
{
  const osg::Vec3f& dims = VectorScaling::boundingBoxSize(bbox);
  return osg::maximum(dims.x(), osg::maximum(dims.y(), dims.z()));
}

float VectorScaling::lineLength(const PlatformModelNode* node, float axisScale)
{
  float adjustedLength = BASE_LINE_LENGTH;
  if (node)
    adjustedLength = VectorScaling::boundingBoxMaxDimension(node->getUnscaledIconBounds());
  return adjustedLength * axisScale;
}

void VectorScaling::generatePoints(osg::Vec3Array& vertices, const osg::Vec3& start, const osg::Vec3& end)
{
  const unsigned int numPointsPerLine = vertices.getNumElements();
  // Avoid divide-by-zero problems
  if (numPointsPerLine < 2)
    return;

  const osg::Vec3 delta = (end - start);
  for (unsigned int k = 0; k < numPointsPerLine - 1; ++k)
  {
    // Translate [0,numPointsPerLine-1) into [0,1)
    const float pct = static_cast<float>(k) / (numPointsPerLine - 1);
    vertices[k] = (start + delta * pct);
  }
  vertices[numPointsPerLine - 1] = end;
}

void VectorScaling::generatePoints(osgEarth::LineDrawable& line, const osg::Vec3& start, const osg::Vec3& end)
{
  const unsigned int numPointsPerLine = line.getNumVerts();
  // Avoid divide-by-zero problems
  if (numPointsPerLine < 2)
    return;

  const osg::Vec3 delta = (end - start);
  for (unsigned int k = 0; k < numPointsPerLine - 1; ++k)
  {
    // Translate [0,numPointsPerLine-1) into [0,1)
    const float pct = static_cast<float>(k) / (numPointsPerLine - 1);
    line.setVertex(k, start + delta * pct);
  }
  line.setVertex(numPointsPerLine - 1, end);
}


//--------------------------------------------------------------------------

SequenceTimeUpdater::SequenceTimeUpdater(osg::FrameStamp* replacementStamp)
  : sceneStamp_(replacementStamp),
    modifiedStamp_(new osg::FrameStamp)
{
  if (sceneStamp_.valid())
    updateModifiedStamp_();
}

SequenceTimeUpdater::~SequenceTimeUpdater()
{
}

void SequenceTimeUpdater::setFrameStamp(osg::FrameStamp* frameStamp)
{
  sceneStamp_ = frameStamp;
  if (sceneStamp_.valid())
    updateModifiedStamp_();
}

void SequenceTimeUpdater::updateModifiedStamp_()
{
  if (!sceneStamp_.valid())
    return;
  *modifiedStamp_ = *sceneStamp_;
  modifiedStamp_->setSimulationTime(modifiedStamp_->getReferenceTime());
}

void SequenceTimeUpdater::operator()(osg::Node* node, osg::NodeVisitor* nv)
{
  // Only apply to Sequence nodes and their children
  osg::ref_ptr<osg::FrameStamp> sceneStamp;
  if (!sceneStamp_.lock(sceneStamp))
  {
    traverse(node, nv);
    return;
  }

  // If the last update time does not matches the scene stamp's time, fix modifiedStamp_
  if (sceneStamp->getFrameNumber() != modifiedStamp_->getFrameNumber())
    updateModifiedStamp_();

  // Copy the frame stamp and update it to a strictly increasing time
  osg::ref_ptr<const osg::FrameStamp> oldFs = nv->getFrameStamp();
  nv->setFrameStamp(modifiedStamp_.get());

  // Visit the Sequence itself
  traverse(node, nv);

  // Revert back to the old time
  nv->setFrameStamp(const_cast<osg::FrameStamp*>(oldFs.get()));
}

//--------------------------------------------------------------------------

StatsTimer::StatsTimer(osgViewer::View* mainView, const std::string& key, RecordFrequency recordFrequency)
  : mainView_(mainView),
    beginKey_(StatsTimer::beginName(key)),
    endKey_(StatsTimer::endName(key)),
    timeTakenKey_(StatsTimer::timeTakenName(key)),
    recordFrequency_(recordFrequency),
    cumulativeMs_(0),
    firstStartTickMs_(0),
    lastStopTickMs_(0),
    startTickMs_(0),
    currentFrameNumber_(0),
    currentFrameStartTickMs_(0)
{
}

StatsTimer::~StatsTimer()
{
  // Stop if we are started
  if (isStarted_())
    stop();
}

int StatsTimer::start()
{
  // Avoid executing if start() called while active; note that due to nested calls
  // it is inadvisable to assert on this condition.
  if (isStarted_())
    return 1;

  // ref_ptr from observer_ptr idiom
  osg::ref_ptr<osgViewer::View> view;
  if (!mainView_.lock(view) || !view.valid() || !view->getFrameStamp())
    return 1;

  // Cache some important values for timing calcs
  const osg::Timer* timer = osg::Timer::instance();
  const osg::Timer_t nowTick = timer->tick();
  const unsigned int thisFrame = view->getFrameStamp()->getFrameNumber();

  // If this is a new frame, we need to reset some stale values
  if (thisFrame != currentFrameNumber_)
  {
    // Record frame if needed
    if (recordFrequency_ == RECORD_PER_FRAME_ON_START || recordFrequency_ == RECORD_PER_FRAME_RESTAMPED_ON_START)
      record_();

    // Reset all values
    reset_();
    currentFrameNumber_ = thisFrame;
    currentFrameStartTickMs_ = view->getStartTick();
    firstStartTickMs_ = nowTick;
  }

  // Save the start tick so we can know the delta when stop() gets called
  startTickMs_ = nowTick;
  return 0;
}

int StatsTimer::stop()
{
  // Avoid stopping if start() has not been called; note that due to nested calls
  // it is inadvisable to assert on this condition.
  if (!isStarted_())
    return 1;

  // Save the current tick, and calculate new cumulative delta
  lastStopTickMs_ = osg::Timer::instance()->tick();
  cumulativeMs_ += (lastStopTickMs_ - startTickMs_);

  // Record the frame if needed
  if (recordFrequency_ == RECORD_PER_STOP)
    record_();
  // Reset startTickMs_ so we're ready for another start() this frame
  startTickMs_ = 0;
  return 0;
}

std::string StatsTimer::beginName(const std::string& key)
{
  return key + " begin";
}

std::string StatsTimer::endName(const std::string& key)
{
  return key + " end";
}

std::string StatsTimer::timeTakenName(const std::string& key)
{
  return key + " time taken";
}

void StatsTimer::addLine(osgViewer::StatsHandler* stats, const std::string& title, const std::string& key, const osg::Vec4& color)
{
  if (!stats)
    return;
  static const float SEC_TO_MSEC_MULTIPLIER = 1000.f;
  static const float MAX_TIME = 0.016f; // 60 fps (1 / 60) == 0.016
  stats->addUserStatsLine(title, color, color,
    StatsTimer::timeTakenName(key),
    SEC_TO_MSEC_MULTIPLIER, true, false,
    StatsTimer::beginName(key),
    StatsTimer::endName(key),
    MAX_TIME);
}

void StatsTimer::removeLine(osgViewer::StatsHandler* stats, const std::string& title)
{
  if (stats)
    stats->removeUserStatsLine(title);
}

bool StatsTimer::isStarted_() const
{
  return startTickMs_ != 0;
}

int StatsTimer::record_()
{
  // Break out if we do not have a frame number; implies invalid data
  if (currentFrameNumber_ == 0)
    return 1;

  // ref_ptr from observer_ptr idiom
  osg::ref_ptr<osgViewer::View> view;
  if (!mainView_.lock(view) || !view.valid() || !view->getViewerBase())
    return 1;
  // Make sure stats are valid
  osg::Stats* stats = view->getViewerBase()->getViewerStats();
  if (!stats)
    return 1;

  // If restamping, update the frame number
  unsigned int frameNumber = currentFrameNumber_;
  if (recordFrequency_ == RECORD_PER_FRAME_RESTAMPED_ON_START)
    frameNumber = simCore::sdkMax(stats->getEarliestFrameNumber(), frameNumber);

  // Calculate the begin and end time for this frame's ticks
  const osg::Timer* timer = osg::Timer::instance();
  const double cumulativeTime = cumulativeMs_ * timer->getSecondsPerTick();
  const double beginTime = timer->delta_s(currentFrameStartTickMs_, firstStartTickMs_);
  const double endTime = timer->delta_s(currentFrameStartTickMs_, lastStopTickMs_);

  // Set the attributes on the stats object for our key on the given frame
  stats->setAttribute(frameNumber, timeTakenKey_, cumulativeTime);
  stats->setAttribute(frameNumber, beginKey_, beginTime);
  stats->setAttribute(frameNumber, endKey_, endTime);
  return 0;
}

void StatsTimer::reset_()
{
  cumulativeMs_ = firstStartTickMs_ = lastStopTickMs_ = 0;
  startTickMs_ = 0;
  currentFrameNumber_ = 0;
  currentFrameStartTickMs_ = 0;
}

//--------------------------------------------------------------------------

ScopedStatsTimerToken::ScopedStatsTimerToken(StatsTimer& tick)
  : tick_(tick)
{
  tick_.start();
}

ScopedStatsTimerToken::~ScopedStatsTimerToken()
{
  tick_.stop();
}

//--------------------------------------------------------------------------

ScopedStatsTimer::ScopedStatsTimer(osgViewer::View* mainView, const std::string& key)
  : statsTimer_(mainView, key, StatsTimer::RECORD_PER_STOP)
{
  statsTimer_.start();
}

//--------------------------------------------------------------------------

RemoveModeVisitor::RemoveModeVisitor(GLenum mode)
  : NodeVisitor(osg::NodeVisitor::TRAVERSE_ALL_CHILDREN),
    mode_(mode)
{
}

void RemoveModeVisitor::apply(osg::Node& node)
{
  osg::StateSet* stateSet = node.getStateSet();
  if (stateSet)
    stateSet->removeMode(mode_);
  osg::NodeVisitor::apply(node);
}

//--------------------------------------------------------------------------

FixDeprecatedDrawModes::FixDeprecatedDrawModes()
  : NodeVisitor(osg::NodeVisitor::TRAVERSE_ALL_CHILDREN)
{
}

void FixDeprecatedDrawModes::apply(osg::Geometry& geom)
{
  // Loop through all of the primitive sets on the geometry
  const unsigned int numPrimSets = geom.getNumPrimitiveSets();
  for (unsigned int k = 0; k < numPrimSets; ++k)
  {
    // Only care about non-nullptr primitive sets
    const osg::PrimitiveSet* primSet = geom.getPrimitiveSet(k);
    if (primSet == nullptr)
      continue;

    // Search for modes that are deprecated in GL3
    if (primSet->getMode() == GL_POLYGON || primSet->getMode() == GL_QUADS || primSet->getMode() == GL_QUAD_STRIP)
    {
      // Turn deprecated geometry into tri-strips; affects whole geometry
      osgUtil::IndexMeshVisitor mesher;
      geom.accept(mesher);
      break;
    }
  }

  // Call into base class method
  osg::NodeVisitor::apply(geom);
}

//--------------------------------------------------------------------------

// Flags pulled from DOFTransform.cpp and map to osgSim::DOFTransform::getLimitationFlags()
static const unsigned int ROTATION_PITCH_LIMIT_BIT = 0x80000000u >> 3;
static const unsigned int ROTATION_ROLL_LIMIT_BIT = 0x80000000u >> 4;
static const unsigned int ROTATION_YAW_LIMIT_BIT = 0x80000000u >> 5;
static const unsigned int ROTATION_LIMIT_MASK = ROTATION_PITCH_LIMIT_BIT | ROTATION_ROLL_LIMIT_BIT | ROTATION_YAW_LIMIT_BIT;

/**
 * osgSim::DOFTransform blindly adds values to deal with DOF Transform animation, scaled on
 * the delta time.  That's fine for most cases, but when limits are disabled and we're still
 * incrementing, you can get large values in the current HPR.  That means "infinite" rotation
 * breaks.  This callback ensures that all rotations are within [0, 2PI] in those cases.
 *
 * This scaling only applies to angle values for HPR, and does not cover infinitely scaling
 * translate or scale values.
 */
class ConstrainHprValues : public osg::Callback
{
public:
  bool run(osg::Object* object, osg::Object* data) override
  {
    // Only work on animated DOFs
    osgSim::DOFTransform* dofXform = dynamic_cast<osgSim::DOFTransform*>(object);
    if (dofXform && dofXform->getAnimationOn())
    {
      const osg::Vec3& increment = dofXform->getIncrementHPR();
      const unsigned long flags = dofXform->getLimitationFlags();
      if ((flags & ROTATION_LIMIT_MASK) != ROTATION_LIMIT_MASK)
      {
        // Constrain from [0,2PI] only in cases where limiting is disabled and we're incrementing the value.
        osg::Vec3f hpr = dofXform->getCurrentHPR();
        if ((flags & ROTATION_YAW_LIMIT_BIT) == 0 && increment.x() != 0)
          hpr.x() = simCore::angFix(hpr.x(), simCore::ANGLEEXTENTS_TWOPI);
        if ((flags & ROTATION_PITCH_LIMIT_BIT) == 0 && increment.y() != 0)
          hpr.y() = simCore::angFix(hpr.y(), simCore::ANGLEEXTENTS_TWOPI);
        if ((flags & ROTATION_ROLL_LIMIT_BIT) == 0 && increment.z() != 0)
          hpr.z() = simCore::angFix(hpr.z(), simCore::ANGLEEXTENTS_TWOPI);
        dofXform->setCurrentHPR(hpr);
      }
    }

    // Continue on
    return traverse(object, data);
  }
};

EnableDOFTransform::EnableDOFTransform(bool enabled)
  : osg::NodeVisitor(osg::NodeVisitor::TRAVERSE_ALL_CHILDREN),
    enabled_(enabled)
{
}

void EnableDOFTransform::apply(osg::Node& node)
{
  osgSim::DOFTransform* dofXform = dynamic_cast<osgSim::DOFTransform*>(&node);
  if (dofXform)
  {
    dofXform->setAnimationOn(enabled_);

    // We want to add a callback to fix a bug in osgSim::DOFTransform, where infinitely
    // increasing HPR values cause precision problems with high scenario delta time values.
    // Without this, infinite rotations will skip and stutter, and not work in real-time playback.
    const osg::Vec3& incr = dofXform->getIncrementHPR();
    // Add a new callback to constrain HPR values using fmod, if needed
    if (enabled_ && (incr.x() != 0.f || incr.y() != 0.f || incr.z() != 0.f))
    {
      if (!findUpdateCallbackOfType<ConstrainHprValues>(dofXform))
        dofXform->addUpdateCallback(new ConstrainHprValues);
    }
  }
  traverse(node);
}

//--------------------------------------------------------------------------

PixelScaleHudTransform::PixelScaleHudTransform()
{
}

PixelScaleHudTransform::PixelScaleHudTransform(const PixelScaleHudTransform& rhs, const osg::CopyOp& copyop)
  : Transform(rhs, copyop),
    invertedMvpw_(rhs.invertedMvpw_)
{
}

bool PixelScaleHudTransform::computeLocalToWorldMatrix(osg::Matrix& matrix, osg::NodeVisitor* nv) const
{
  if (_referenceFrame == RELATIVE_RF)
    matrix.preMult(computeMatrix_(nv));
  else // absolute
    matrix = computeMatrix_(nv);
  return true;
}

bool PixelScaleHudTransform::computeWorldToLocalMatrix(osg::Matrix& matrix, osg::NodeVisitor* nv) const
{
  if (_referenceFrame == RELATIVE_RF)
    matrix.postMult(osg::Matrix::inverse(computeMatrix_(nv)));
  else // absolute
    matrix = osg::Matrix::inverse(computeMatrix_(nv));
  return true;
}

osg::Matrixd PixelScaleHudTransform::computeMatrix_(osg::NodeVisitor* nv) const
{
  osg::CullStack* cs = nv ? nv->asCullStack() : nullptr;
  if (cs)
  {
    const double dpr = simVis::DevicePixelRatioUtils::getDpr();
    // Scale logical coordinates up to physical pixels before applying the inverse MVPW
    invertedMvpw_ = osg::Matrixd::scale(dpr, dpr, 1.0) * osg::Matrix::inverse(*cs->getMVPW());
  }
  return invertedMvpw_;
}

//--------------------------------------------------------------------------

ViewportSizeCallback::ViewportSizeCallback(std::function<void(const osg::Vec2f&)> func)
  : windowSize_(0.f, 0.f),
    func_(func)
{
}

bool ViewportSizeCallback::handle(const osgGA::GUIEventAdapter& ea, osgGA::GUIActionAdapter& aa, osg::Object*, osg::NodeVisitor*)
{
  // RESIZE does not always emit correctly, especially starting in full screen mode, so use FRAME and always check size
  if (ea.getEventType() == osgGA::GUIEventAdapter::FRAME)
  {
    // Cannot rely on getWindowWidth(), need to check viewport
    const osg::View* view = aa.asView();
    if (!view || !view->getCamera() || !view->getCamera()->getViewport())
      return false;
    // Pull the width and height out of the viewport
    const osg::Viewport* vp = view->getCamera()->getViewport();
    const osg::Vec2f newSize(vp->width(), vp->height());
    if (newSize == windowSize_)
      return false;
    windowSize_ = newSize;
    func_(windowSize_);
  }
  return false;
}

osg::Vec2f ViewportSizeCallback::windowSize() const
{
  return windowSize_;
}

//--------------------------------------------------------------------------

FilteringOsgNotifyDecorator::FilteringOsgNotifyDecorator(osg::NotifyHandler* child)
  : osg::NotifyHandler(),
    child_(child)
{
  if (!child_)
    child_ = new osg::StandardNotifyHandler;
}

FilteringOsgNotifyDecorator::~FilteringOsgNotifyDecorator()
{
}

void FilteringOsgNotifyDecorator::addFilter(const std::string& filter)
{
  filters_.push_back(filter);
}

void FilteringOsgNotifyDecorator::notify(osg::NotifySeverity severity, const char* message)
{
#ifdef _WIN32
  // Convert message to std::string for easier manipulation
  std::string msg(message);
  // SIM-18144 details issues with 571. - 573. drivers on Windows; check if the message contains the specific error
  for (const auto& filter : filters_)
  {
    if (msg.contains(filter))
    {
      if (filter.contains("detected OpenGL error 'invalid operation' at after RenderBin::draw(..)"))
      {
        // modify the message to insert helpful info, before any existing newline
        const auto pos = msg.find('\n');
        msg.insert(pos, ". Disabling NVIDIA's threaded optimization is strongly recommended.");
        child_->notify(severity, msg.c_str());
      }
      // suppress anything else
      return;
    }
  }
#endif
  child_->notify(severity, message);
}

FilteringOsgNotifyDecorator* installFilteringOsgNotifyDecorator()
{
  osg::ref_ptr<FilteringOsgNotifyDecorator> decorator = new FilteringOsgNotifyDecorator(osg::getNotifyHandler());

  // Add invalid operation filter due to NVIDIA driver bug from March 2025 onward, affect NVIDIA 571+
  decorator->addFilter("detected OpenGL error 'invalid operation' at after RenderBin::draw(..)");

  // OSG takes ownership in its own ref_ptr
  osg::setNotifyHandler(decorator.get());
  return decorator.get();
}

/** Node visitor that searches for animation management; use with accept() */
class AnimationVisitor : public osg::NodeVisitor
{
public:
  /** Constructs the visitor */
  AnimationVisitor()
    : osg::NodeVisitor(osg::NodeVisitor::TRAVERSE_ALL_CHILDREN)
  {
  }

  /** Override the apply() method to traverse the node and subgraph */
  void apply(osg::Node& node) override
  {
    if (mgr_.valid())
      return;

    // Visit all update callbacks for the node
    auto* callback = node.getUpdateCallback();
    while (callback)
    {
      mgr_ = dynamic_cast<osgAnimation::BasicAnimationManager*>(callback);
      if (mgr_.valid())
        return;
      if (callback->getNestedCallback() == callback)
        break;
      callback = callback->getNestedCallback();
    }

    traverse(node);
  }

  /** Returns the manager that was found in the search, or nullptr if none */
  osgAnimation::BasicAnimationManager* foundManager() const
  {
    return mgr_.get();
  }

private:
  osg::observer_ptr<osgAnimation::BasicAnimationManager> mgr_;
};

osgAnimation::BasicAnimationManager* findAnimationManager(osg::Node* node)
{
  if (!node)
    return nullptr;
  AnimationVisitor v;
  node->accept(v);
  return v.foundManager();
}

osg::ref_ptr<osg::Image> readImageFromSpan(std::span<const uint8_t> data, const std::string& format)
{
  if (data.empty())
    return nullptr;

  // Convert span to a string to feed the stringstream
  std::string dataStr(reinterpret_cast<const char*>(data.data()), data.size());
  std::stringstream stream(dataStr);

  // Ask OSG to parse the stream as a PNG
  osgDB::ReaderWriter* rw = osgDB::Registry::instance()->getReaderWriterForExtension(format);
  if (rw)
  {
    osgDB::ReaderWriter::ReadResult rr = rw->readImage(stream);
    if (rr.success())
      return rr.getImage();
  }
  return nullptr;
}

osg::ref_ptr<osg::Image> makeCursorTranslateImage()
{
  return readImageFromSpan(cursorTranslatePng, "png");
}

osg::ref_ptr<osg::Image> makeCursorRotateImage()
{
  return readImageFromSpan(cursorRotatePng, "png");
}

osg::ref_ptr<osg::Image> makeCursorDiagonalLlUrImage()
{
  return readImageFromSpan(cursorScaleUlLrPng, "png");
}

}
