/////////////////////////////////////////////////////////////////////////////
// Name:            mathplot.h
// Purpose:         Framework for plotting in wxWindows
// Original Author: David Schalig
// Maintainer:      Davide Rondini
// Contributors:    Jose Luis Blanco, Val Greene, Lionel Reynaud, Dave Nadler, MortenMacFly,
//                  Oskar Waldemarsson (for multi Y axis and corrections)
// Created:         21/07/2003
// Last edit:       24/11/2026
// Copyright:       (c) David Schalig, Davide Rondini
// Licence:         wxWindows licence
/////////////////////////////////////////////////////////////////////////////

#ifndef MATHPLOT_H_INCLUDED
#define MATHPLOT_H_INCLUDED

/** @file mathplot.h */
/** @mainpage wxMathPlot
 wxMathPlot is a framework for mathematical graph plotting in wxWindows.

 The framework is designed for convenience and ease of use.

 @section screenshots Screenshots
 <a href="http://wxmathplot.sourceforge.net/screenshot.shtml">Go to the screenshots page.</a>

 @section overview Overview
 The heart of wxMathPlot is mpWindow, which is a 2D canvas for plot layers.
 mpWindow can be embedded as subwindow in a wxPane, a wxFrame, or any other wxWindow.
 mpWindow provides a zoomable and moveable view of the layers. The current view can
 be controlled with the mouse, the scrollbars, and a context menu.

 Plot layers are implementations of the abstract base class mpLayer. Those can
 be function plots, scale rulers, or any other vector data visualisation. wxMathPlot provides two mpLayer
 implementations for plotting horizontal and vertical rulers: mpScaleX and mpScaleY.
 For convenient function plotting a series of classes derived from mpLayer are provided, like mpFX, mpProfile,
 mpLegend and so on. These base classes already come with plot code, user's own functions can be implemented
 by overriding just one member for retrieving a function value.

 mpWindow has built-in support for mouse-based pan and zoom through intuitive combinations of buttons and
 the mouse wheel. It also incorporates an optional caching mechanism to avoid flicker. Plots can be
 easily sent to printers or exported in bitmap formats like PNG, BMP or JPEG.

 @section coding Coding conventions
 wxMathPlot sticks to wxWindow's coding conventions. <br>
 All entities defined by wxMathPlot have the prefix <i>mp</i>.

 @section author Author and license
 wxMathPlot is published under the terms of the wxWindow license.<br>
 The original author is David Schalig <mrhill@users.sourceforge.net>.<br>
 From June 2007 ~ 2023 the project was maintained by Davide Rondini <cdron77@users.sourceforge.net>.<br>
 Original Authors possibly can be contacted via the original wxMathPlot's homepage at
 https://sourceforge.net/projects/wxmathplot. <br>
 Current maintainers can be contacted via https://github.com/GitHubLionel/wxMathPlot <br>
 Contributors:<br>
 Jose Luis Blanco, Val Greene, Lionel Reynaud, Dave Nadler, MortenMacFly, Oskar Waldemarsson<br>

 @section MP_ENABLE_CONFIG Optional configuration window
 Define the preprocessor symbol `MP_ENABLE_CONFIG` to have a configuration window. In this dialog box window,
 the user can modify most plot properties like displayed series, title, legend, scale, ...
 @sa MathPlotConfigDialog

 @section MP_ENABLE_NAMESPACE Optional namespace
 Define the preprocessor symbol `MP_ENABLE_NAMESPACE` to place all wxMathPlot components within the `namespace MathPlot`.

 @section MP_USER_INCLUDE Optional user include configuration hook
 Define the preprocessor symbol `MP_USER_INCLUDE` to the base name of a
 header, without the `.h` suffix, to have mathplot.h include your custom header.
 This can be used for custom internationalization support
 or other project-specific integration. For example:
 @code
 #define MP_USER_INCLUDE MyIncludeFile
 @endcode
 ...causes mathplot.h to include `MyIncludeFile.h`.

 @section C++ Version Compatibility
 Mathplot Version 2.1 was last version compatible with C++ 14
 This version requires at least C++17 because of the use of 'optional' library and 'structured binding' feature

 */

// mathplot_EXPORTS definition uses windows dll to export function.
// mathplot_EXPORTS will be defined by cmake
#ifdef mathplot_EXPORTS
  /// Definition uses windows dll to export function.
  #define WXDLLIMPEXP_MATHPLOT WXEXPORT
  /// Definition uses windows dll to export data type.
  #define WXDLLIMPEXP_DATA_MATHPLOT(type) WXEXPORT type
#else // not making DLL
  /// Definition uses windows dll to export function.
  #define WXDLLIMPEXP_MATHPLOT
  /// Definition uses windows dll to export data type.
  #define WXDLLIMPEXP_DATA_MATHPLOT(type) type
#endif

#if defined(__GNUG__) && !defined(__APPLE__) && !defined(__INTEL_CLANG_COMPILER) && !defined(__clang__)
  #pragma interface "mathplot.h"
#endif

#include <cassert>  // For assert debug message (assert is disabled if NDEBUG is defined)
#include <vector>
#include <map>
#include <unordered_map>

#include <optional>
/// Shortcut to optional unsigned integer type.
typedef std::optional<unsigned int> mpOptional_uint;
/// Shortcut to optional integer type..
typedef std::optional<int> mpOptional_int;

// #include <wx/wx.h>
#include <wx/defs.h>
#include <wx/menu.h>
#include <wx/scrolwin.h>
#include <wx/event.h>
#include <wx/dynarray.h>
#include <wx/pen.h>
#include <wx/dcmemory.h>
#include <wx/string.h>
#include <wx/print.h>
#include <wx/image.h>
#include <wx/intl.h>

#include <cmath>
#include <deque>
#include <algorithm>

#if defined(MP_USER_INCLUDE)
  /// Expand a macro argument to a string literal.
  #define xstr(x) #x
  /// Expand a macro and then stringify the expanded result.
  #define str(x) xstr(x)
  #define header MP_USER_INCLUDE.h
  #include str(header)
  #undef header
#endif

#if defined(MP_ENABLE_CONFIG) || defined(ENABLE_MP_CONFIG)
  #include "MathPlotConfig.h"
#endif // MP_ENABLE_CONFIG

/**
 * A simple plot component for wxWidgets
 */

#if defined(MP_ENABLE_NAMESPACE) || defined(ENABLE_MP_NAMESPACE)
  namespace MathPlot {
#endif // MP_ENABLE_NAMESPACE

#ifdef MP_ENABLE_DEBUG
  // For memory leak debug
  #ifdef _WIN32
    #ifdef _DEBUG
      #include <crtdbg.h>
      #define DEBUG_NEW new(_NORMAL_BLOCK ,__FILE__, __LINE__)
    #else
      #define DEBUG_NEW new
    #endif // _DEBUG
  #endif // _WINDOWS
#endif // MP_ENABLE_DEBUG

/// Default minimum separation for axes in pixels between the X axis and the plot border.
#define MP_X_BORDER_SEPARATION 40
/// Default minimum separation in pixels between Y axes and the plot border.
#define MP_Y_BORDER_SEPARATION 60

/// When setting x labels in date/time format, convert input time to local time.
#define MP_X_LOCALTIME 0x10
/// When setting x labels in date/time format, convert input time to UTC time (or just leave it raw).
#define MP_X_UTCTIME 0x20
/// Shortcut for MP_X_UTCTIME
#define MP_X_RAWTIME MP_X_UTCTIME

/// An epsilon for float comparison to 0
#define MP_EPSILON   1e-30
/// Nullity test. Old solution is to test according small epsilon: (fabs(x) > MP_EPSILON)
#define MP_ISNOTNULL(x) (std::fpclassify(x) != FP_ZERO)

/// A small extra margin for the plot boundary
#define MP_EXTRA_MARGIN  8

/// Default value for zoom around a point (default -1 is no zoom)
#define MP_ZOOM_AROUND_CENTER  -1

//-----------------------------------------------------------------------------
// classes
//-----------------------------------------------------------------------------

/// Definition for RTTI. @sa https://docs.wxwidgets.org/trunk/overview_rtti.html
#define DECLARE_DYNAMIC_CLASS_MATHPLOT(mp_class)  wxDECLARE_DYNAMIC_CLASS(mp_class)

class WXDLLIMPEXP_MATHPLOT mpLayer;
class WXDLLIMPEXP_MATHPLOT mpFunction;
class WXDLLIMPEXP_MATHPLOT mpLine;
class WXDLLIMPEXP_MATHPLOT mpHorizontalLine;
class WXDLLIMPEXP_MATHPLOT mpVerticalLine;
class WXDLLIMPEXP_MATHPLOT mpFX;
class WXDLLIMPEXP_MATHPLOT mpFY;
class WXDLLIMPEXP_MATHPLOT mpFXY;
class WXDLLIMPEXP_MATHPLOT mpFXYVector;
class WXDLLIMPEXP_MATHPLOT mpFXGeneric;
class WXDLLIMPEXP_MATHPLOT mpGaussian;
class WXDLLIMPEXP_MATHPLOT mpNormal;
class WXDLLIMPEXP_MATHPLOT mpProfile;
class WXDLLIMPEXP_MATHPLOT mpChart;
class WXDLLIMPEXP_MATHPLOT mpBarChart;
class WXDLLIMPEXP_MATHPLOT mpScale;
class WXDLLIMPEXP_MATHPLOT mpScaleX;
class WXDLLIMPEXP_MATHPLOT mpScaleY;
class WXDLLIMPEXP_MATHPLOT mpInfoLayer;
class WXDLLIMPEXP_MATHPLOT mpInfoCoords;
class WXDLLIMPEXP_MATHPLOT mpInfoLegend;
class WXDLLIMPEXP_MATHPLOT mpWindow;
class WXDLLIMPEXP_MATHPLOT mpText;
class WXDLLIMPEXP_MATHPLOT mpTitle;
class WXDLLIMPEXP_MATHPLOT mpPrintout;
class WXDLLIMPEXP_MATHPLOT mpMovableObject;
class WXDLLIMPEXP_MATHPLOT mpCovarianceEllipse;
class WXDLLIMPEXP_MATHPLOT mpPolygon;
class WXDLLIMPEXP_MATHPLOT mpBitmapLayer;

#if defined(MP_ENABLE_CONFIG) || defined(ENABLE_MP_CONFIG)
class MathPlotConfigDialog;
#endif // MP_ENABLE_CONFIG

/// A rectangle structure in several (integer) flavors
struct mpRect
{
    union {
        struct
        {
            wxCoord startPx;
            wxCoord startPy;
            wxCoord endPx;
            wxCoord endPy;
        };
        struct
        {
            wxCoord left;
            wxCoord top;
            wxCoord right;
            wxCoord bottom;
        };
        struct
        {
            wxCoord x1;
            wxCoord y1;
            wxCoord x2;
            wxCoord y2;
        };
        wxCoord tab[4];  //!< Alternate array-style access to the rectangle coordinates.
    };

    /// Default constructor
    mpRect() : startPx(0), startPy(0), endPx(0), endPy(0) {}

    /// Constructor with initialisation of the rectangle
    mpRect(wxCoord x1, wxCoord y1, wxCoord x2, wxCoord y2)
        : startPx(x1), startPy(y1), endPx(x2), endPy(y2) {}

    /**
     * Create standard wxWidgets rectangle defined by this object's start and end points
     * @return wxRect object
     */
    wxRect GetRect(void) const
    {
      return wxRect(startPx, startPy, endPx - startPx, endPy - startPy);
    }

    /**
     * Get the width of the rectangle defined by this object's left and right coordinates
     * @return Width of the rectangle
     */
    int GetWidth() const
    {
      return right - left;
    }

    /**
     * Get the height of the rectangle defined by this object's top and bottom coordinates
     * @return Height of the rectangle
     */
    int GetHeight() const
    {
      return bottom - top;
    }

};
static_assert(sizeof(mpRect) == 4 * sizeof(wxCoord));

/**
 * @brief Represents a numeric range with minimum and maximum values.
 * This struct holds a range defined by `min` and `max` values.
 * It supports equality comparison using the default `operator==`.
 */
template<typename T>
struct mpRange
{
    T min = 0;  //!< The min value of the range
    T max = 0;  //!< The max value of the range

    /// Default constructor
    mpRange()
    {
      min = 0;
      max = 0;
    }

    /// Create range with the 2 values
    mpRange(T value1, T value2)
    {
      if (value1 < value2)
      {
        min = value1;
        max = value2;
      }
      else
      {
        min = value2;
        max = value1;
      }
    }

    /// Initialize min and max
    void Set(T value_)
    {
      min = value_;
      max = value_;
    }

    /// Set min, max function
    void Set(T min_, T max_)
    {
      min = min_;
      max = max_;
    }

    /// Set min function, correct max
    void SetMin(T min_)
    {
      min = min_;
      if (max < min)
        max = min;
    }

    /// Set max function, correct min
    void SetMax(T max_)
    {
      max = max_;
      if (min > max)
        min = max;
    }

    /// Assign values to min and max
    void Assign(T value1, T value2)
    {
      if (value1 < value2)
      {
        min = value1;
        max = value2;
      }
      else
      {
        min = value2;
        max = value1;
      }
    }

    /// Check if this mpRange has been assigned any values
    bool IsSet() const
    {
      return ((min != 0) || (max != 0));
    }

    /** Update range according new value:
     * Expand the range to include the value.
     * If value < min then min = value and if value > max then max = value
     */
    void Update(T value)
    {
      if (value < min)
        min = value;
      else if (value > max)
        max = value;
    }

    /** Update range with new min and max values if this expand the range
     * If min_ < min then min = min_ and if max_ > max then max = max_
     */
    void Update(T min_, T max_)
    {
      if (min_ < min)
        min = min_;
      if (max_ > max)
        max = max_;
    }

    /** Update range with new range values if this expand the range
     */
    void Update(mpRange range)
    {
      if (range.min < min)
        min = range.min;
      if (range.max > max)
        max = range.max;
    }

    /// Check to always have a range. If min = max then introduce the 0 to make a range.
    void Check(void)
    {
      if (min == max)
      {
        if (max > 0)
          min = 0;
        else
          max = 0;
      }
    }

    /// Length of the range
    T Length(void) const
    {
      return max - min;
    }

    /// Center of the range
    T GetCenter(void) const
    {
      return (min + max) / 2;
    }

    /// Max absolute value of the range
    T GetMaxAbs(void) const
    {
      return std::max(fabs(min), fabs(max));
    }

    /// Convert to log range
    void ToLog(void)
    {
      min = (min > 0) ? log10(min) : 0;
      max = (max > 0) ? log10(max) : 0;
    }

    /// Return true if the point is inside the range (min and max included)
    bool PointIsInside(T point) const
    {
      return ((point >= min) && (point <= max));
    }

    #if (defined(__cplusplus) && (__cplusplus > 201703L)) // C++20 or newer
      bool operator==(const mpRange&) const = default;
    #else
      /// Compare two ranges for equality.
      bool operator==(const mpRange &other) const
      {
        return (min == other.min) && (max == other.max);
      }
      /// Compare two ranges for inequality.
      bool operator!=(const mpRange& other) const
      {
        return !(*this == other);
      }
    #endif
};

/**
 * A structure for computation of bounds in real units (not in screen pixel)
 * X refer to X axis
 * Y refer to Y axis
 */
struct [[deprecated("Deprecated! No longer used as X and Y are now separated")]] mpFloatRect
{
  mpRange<double> x;               //!< range over x direction
  std::vector<mpRange<double>> y;  //!< array of range over all y directions

  /**
   * Construct a new mpFloatRect using it's parent mpWindow to obtain
   * the number of Y-scales to use. This makes sure that the y-size
   * always matches the parent mpWindow y-size
   * @param w parent mpWindow from which to obtain informations
   */
  explicit mpFloatRect(mpWindow& w);

  /// Only allow constructor with mpWindow supplied
  mpFloatRect() = delete;

  /**
   * Is point inside this bounding box?
   * @param px x-coordinate
   * @param py y-coordinate
   * @param yAxisID the y-axis ID (default 0, the first y axis)
   */
  bool PointIsInside(const double px, const double py, const size_t yAxisID = 0) const {
    if (yAxisID < y.size())
    {
      if( (px < x.min || px > x.max) ||
          (py < y[yAxisID].min || py > y[yAxisID].max))
      {
        return false;
      }
    }
    else
    {
      return false;
    }

    return true;
  }

  /**
   * Update bounding box to include this point
   * @param px x-coordinate
   * @param py y-coordinate
   * @param yAxisID the y-axis ID (default 0, the first y axis)
   */
  void UpdateBoundingBoxToInclude(const double px, const double py, const size_t yAxisID = 0) {
    assert(yAxisID < y.size());
    if (yAxisID < y.size())
    {
      if      (px  < x.min ) x.min = px;
      else if (px  > x.max ) x.max = px;
      if      (py  < y[yAxisID].min ) y[yAxisID].min = py;
      else if (py  > y[yAxisID].max ) y[yAxisID].max = py;
    }
  }

  /**
   * Initialize bounding box with an initial point
   * @param px x-coordinate
   * @param py y-coordinate
   * @param yAxisID the y-axis ID (default 0, the first y axis)
   */
  void InitializeBoundingBox(const double px, const double py, const size_t yAxisID = 0) {
    assert(yAxisID < y.size());
    if (yAxisID < y.size())
    {
      x.min = x.max = px;
      y[yAxisID].min = y[yAxisID].max = py;
    }
  }
  /// Is mpFloatRect set ?
  bool IsNotSet(mpWindow& w) const { const mpFloatRect def(w); return *this==def; }
  /// Equal operator
#if (defined(__cplusplus) && (__cplusplus > 201703L)) // C++ > C++17 (MSVC requires <AdditionalOptions>/Zc:__cplusplus</AdditionalOptions>
  bool operator==(const mpFloatRect&) const = default;
#else
  // We compare with an epsilon precision
  // NOTE: should be unnecessary as we are looking for any changes; normally this will be an exact match or a real change...
  bool operator==(const mpFloatRect& rect) const
  {
    auto Same = [](const double a, const double b) {
      return std::fabs(a - b) < MP_EPSILON;
    };

    // Compare scalar members
    if (!Same(x.min, rect.x.min) || !Same(x.max, rect.x.max))
    {
      return false;
    }

    // Compare vector sizes
    if (y.size() != rect.y.size())
    {
      return false;
    }

    // Compare each Y boundary
    for (size_t i = 0; i < y.size(); ++i)
    {
      if (!Same(y[i].min, rect.y[i].min) ||
          !Same(y[i].max, rect.y[i].max)  )
      {
        return false;
      }
    }

    return true;
  }
#endif
};

/**
 * Define a simple rectangular box
 * X refer to X axis
 * Y refer to Y axis
 */
struct mpFloatRectSimple
{
  mpRange<double> x;   //!< range over x direction
  mpRange<double> y;   //!< range over y direction

  /**
   * Construct a simple rectangular box
   * @param x_ range over x direction
   * @param y_ range over y direction
   */
  mpFloatRectSimple(const mpRange<double> x_, const mpRange<double> y_) : x(x_), y(y_) { };

  /** Is point inside this bounding box?
   * @param px: point on x-axis
   * @param py: point on y-axis
   * @return true if point is inside the box
   */
  bool PointIsInside(const double px, const double py) const {
    return x.PointIsInside(px) && y.PointIsInside(py);
  }

  /** Update bounding box (X and Y axis) to include this point.
   * Expand the range to include the point.
   * @param px: point on x-axis
   * @param py: point on y-axis
   */
  void UpdateBoundingBoxToInclude(const double px, const double py)
  {
    x.Update(px);
    y.Update(py);
  }

  /** Initialize bounding box with an initial point
   * @param px: point on x-axis
   * @param py: point on y-axis
   */
  void InitializeBoundingBox(const double px, const double py)
  {
    x.Set(px, px);
    y.Set(py, py);
  }
};

/// Result of mpWindow::GetClosestPlot: the colour and data-space
/// coordinates of the plot point closest to a given pixel.
struct mpPlotHit
{
  wxColour colour;      //!< pen colour of the matched plot layer
  wxRealPoint coords;   //!< data-space (x, y) of the closest point
};

/** Command IDs used by mpWindow
 * Same order for the popup menu
 */
enum
{
  mpID_FIT = 2000,         //!< Fit view to match bounding box of all layers
  mpID_ZOOM_IN,            //!< Zoom into view at clickposition / window center
  mpID_ZOOM_OUT,           //!< Zoom out
  mpID_CENTER,             //!< Center view on click position
  mpID_LOCKASPECT,         //!< Lock x/y scaling aspect
  mpID_TOGGLE_GRID,        //!< Show/Hide grids
  mpID_TOGGLE_COORD,       //!< Show/Hide info coord
  mpID_SCREENSHOT,         //!< Copy a screen shot to the clipboard
#if defined(MP_ENABLE_CONFIG) || defined(ENABLE_MP_CONFIG)
  mpID_CONFIG,             //!< Configuration
#endif // MP_ENABLE_CONFIG
  mpID_LOAD_FILE,          //!< Load a file
  mpID_HELP_MOUSE,         //!< Shows information about the mouse commands
  mpID_FULLSCREEN          //!< Toggle fullscreen only if parent is a frame windows
};

/// Location for the Info layer
typedef enum __mp_Location_Type
{
  mpMarginLeftCenter,    //!< Align the info in margin center-left
  mpMarginTopLeft,       //!< Align the info in margin top-left
  mpMarginTopCenter,     //!< Align the info in margin center-top
  mpMarginTopRight,      //!< Align the info in margin top-right
  mpMarginRightCenter,   //!< Align the info in margin center-right
  mpMarginBottomLeft,    //!< Align the info in margin bottom-left
  mpMarginBottomCenter,  //!< Align the info in margin center-bottom
  mpMarginBottomRight,   //!< Align the info in margin bottom-right
  mpMarginUser,          //!< User defined position. Can be change by mouse drag
  mpCursor               //!< only for mpInfoCoords
} mpLocation;

/// Alignment for X axis
typedef enum __XAxis_Align_Type
{
  mpALIGN_BORDER_BOTTOM = 10, //!< Align the x-axis towards bottom border
  mpALIGN_BOTTOM,             //!< Align the x-axis towards bottom plot
  mpALIGN_CENTERX,            //!< Align the x-axis center plot
  mpALIGN_TOP,                //!< Align the x-axis towards top plot
  mpALIGN_BORDER_TOP          //!< Align the x-axis towards top border
} mpXAxis_Align;

/// Alignment for Y axis
typedef enum __YAxis_Align_Type
{
  mpALIGN_BORDER_LEFT = 20, //!< Align the y-axis towards left border
  mpALIGN_LEFT,             //!< Align the y-axis towards left plot
  mpALIGN_CENTERY,          //!< Align the y-axis center plot
  mpALIGN_RIGHT,            //!< Align the y-axis towards right plot
  mpALIGN_BORDER_RIGHT      //!< Align the y-axis towards right border
} mpYAxis_Align;

/// Plot alignment (which corner should plot be placed)
typedef enum __Plot_Align_Name_Type
{
  mpALIGN_NW = 5,  //!< Align the plot label towards the northwest
  mpALIGN_NE,      //!< Align the plot label towards the northeast
  mpALIGN_SE,      //!< Align the plot label towards the southeast
  mpALIGN_SW       //!< Align the plot label towards the southwest
} mpPlot_Align;

/// Style for the Legend layer
typedef enum __mp_Style_Type
{
  mpLegendLine,    //!< Show legend items with line with the same pen of referred mpLayer
  mpLegendSquare,  //!< Show legend items with small square with the same color of referred mpLayer
  mpLegendSymbol   //!< Show legend items with symbol used with the referred mpLayer
} mpLegendStyle;

/// Direction for the Legend layer
typedef enum __mp_Direction_Type
{
  mpVertical,      //!< each visible plot is described on its own line, one above the other
  mpHorizontal     //!< legend components follow each other horizontally on a single line
} mpLegendDirection;

/// Displaying a symbol instead of a point in the plot function
typedef enum __Symbol_Type
{
  mpsNone,         //!< No symbol is drawing
  mpsCircle,       //!< Draw a circle
  mpsSquare,       //!< Draw a square
  mpsUpTriangle,   //!< Draw a triangle up oriented
  mpsDownTriangle, //!< Draw a triangle down oriented
  mpsCross,        //!< Draw a cross X
  mpsPlus          //!< Draw a plus +
} mpSymbol;

//-----------------------------------------------------------------------------
// mpLayer sub_type values
//-----------------------------------------------------------------------------

/// sub_type values for mpLAYER_INFO
typedef enum __Info_Type
{
  mpiNone,     //!< sub type not defined (should be never used)
  mpiInfo,     //!< sub type for mpInfoLayer layer
  mpiCoords,   //!< sub type for mpInfoCoords layer
  mpiLegend    //!< sub type for mpInfoLegend layer
} mpInfoType;

/// sub_type values for mpLAYER_TEXT
typedef enum __Text_Type
{
  mptNone,     //!< sub type not defined (should be never used)
  mptText,     //!< sub type for mpText layer
  mptTitle     //!< sub type for mpTitle layer
} mpTextType;

/// sub_type values for mpLAYER_PLOT and mpLAYER_LINE
typedef enum __Function_Type
{
  mpfNone,       //!< sub type not defined (should be never used)
  mpfFX,         //!< sub type for mpFX function
  mpfFY,         //!< sub type for mpFY function
  mpfFXY,        //!< sub type for mpFXY function
  mpfFXYVector,  //!< sub type for mpFXYVector function
  mpfMovable,    //!< sub type for mpMovableObject function
  mpfLine,       //!< sub type for mpLine function
  mpfAllType     //!< sub type for all layers who are function. @sa mpFunction
} mpFunctionType;

/// sub_type values for mpLAYER_AXIS
typedef enum __Scale_Type
{
  mpsScaleNone,     //!< sub type not defined (should be never used)
  mpsScaleX,        //!< sub type for mpScaleX
  mpsScaleY,        //!< sub type for mpScaleY
  mpsAllType        //!< sub type for all layers who are scale. @sa mpScale
} mpScaleType;

/// sub_type values for mpLAYER_CHART
typedef enum __Chart_Type
{
  mpcChartNone,     //!< sub type not defined (should be never used)
  mpcBarChart,      //!< sub type for mpBarChart
  mpcPieChart,      //!< sub type for mpPieChart
  mpcAllType        //!< sub type for all layers who are chart. @sa mpChart
} mpChartType;

/// enum for left button mouse action: box zoom or drag
enum mpMouseButtonAction
{
  mpMouseBoxZoom,     //!< Mouse action draw a box to zoom inside
  mpMouseDragZoom,    //!< Mouse action drag the plot
};

/// enum for label for grid
enum mpLabelType
{
  /** Set label for axis in auto mode, automatically switch between decimal and scientific notation */
  mpLabel_AUTO,
  /** Set label for axis in decimal notation, with number of decimals automatically calculated based on zoom level */
  mpLabel_DECIMAL,
  /** Set label for axis in scientific notation */
  mpLabel_SCIENTIFIC,
  /** Set label for axis in time mode: the value is represented as minutes:seconds.milliseconds if time
   * is less than 2 minutes, hours:minutes:seconds otherwise. */
  mpLabel_TIME,
  /** Set label for axis in hours mode: the value is always represented as hours:minutes:seconds. */
  mpLabel_HOURS,
  /** Set label for axis in date mode: the value is always represented as yyyy-mm-dd. */
  mpLabel_DATE,
  /** Set label for axis in datetime mode: the value is always represented as yyyy-mm-ddThh:mm:ss. */
  mpLabel_DATETIME,
  /** Set label user defined */
  mpLabel_USER,
  /** Set no label for axis (useful for bar) */
  mpLabel_NONE,
};

//-----------------------------------------------------------------------------
// mpLayer
//-----------------------------------------------------------------------------

/// Major type of an mpLayer (detail is in subtype)
typedef enum __mp_Layer_Type
{
  mpLAYER_UNDEF,   //!< Layer type undefined; SHOULD NOT BE USED
  mpLAYER_AXIS,    //!< Axis type layer
  mpLAYER_PLOT,    //!< Plot type layer
  mpLAYER_INFO,    //!< Info box type layer
  mpLAYER_TEXT,    //!< Text box type layer
  mpLAYER_BITMAP,  //!< Bitmap type layer
  mpLAYER_LINE,    //!< Line (horizontal or vertical) type layer
  mpLAYER_CHART,   //!< Chart type layer (bar chart)
} mpLayerType;

/**
 * Z order for drawing layer
 * Background is the deeper (bitmap layer)
 * Then draw axis, custom layer, function, info (info, coord, legend, ...) and finally text (text, title)
 */
typedef enum __mp_Layer_ZOrder
{
  mpZIndex_BACKGROUND,   //!< Bitmap type layer
  mpZIndex_AXIS,         //!< Axis type layer
  mpZIndex_LINE,         //!< Line (horizontal or vertical) type layer
  mpZIndex_PLOT,         //!< Plot (function) type layer
  mpZIndex_CHART,        //!< Chart type layer
  mpZIndex_INFO,         //!< Info box type layer
  mpZIndex_TEXT,         //!< Text box type layer
  mpZIndex_END           //!< Just the end of ZOrder
} mpLayerZOrder;

/**
 * Action to do with the object associated to the layer when we delete it. We can:
 * - mpNoDelete: keep the object
 * - mpYesDelete: delete the object if CanDelete is true
 * - mpForceDelete: delete the object in any cases
 */
typedef enum __mp_Delete_Action
{
  mpNoDelete,     //!< Keep the object, just remove the layer from the layer list
  mpYesDelete,    //!< Delete the object if CanDelete is true and remove it from the layer list
  mpForceDelete   //!< Delete the object regardless of the CanDelete value and remove it from the layer list
} mpDeleteAction;

/** Plot layer, abstract base class.
 Any number of mpLayer implementations can be attached to mpWindow.
 Examples for mpLayer implementations are function graphs, or scale rulers.

 For convenience mpLayer defines a name, a font (wxFont), a pen (wxPen),
 and a continuity property (bool) as class members.
 The default values at constructor are the default font, a black pen, and
 continuity set to false (draw separate points).
 These may or may not be used by implementations.
 */
class WXDLLIMPEXP_MATHPLOT mpLayer: public wxObject
{
  public:
    /**
     * The base class of all layer objects
     * @param layerType the top level type of the layer. @sa mpLayerType
     */
    explicit mpLayer(mpLayerType layerType);

    ~mpLayer() override = default;

    /** Set the wxWindow handle
     */
    void SetWindow(mpWindow &w)
    {
      m_win = &w;
    }

    /** Check whether this layer has a bounding box.
     The default implementation returns \a TRUE. Override and return
     FALSE if your mpLayer implementation should be ignored by the calculation
     of the global bounding box for all layers in a mpWindow.
     @retval TRUE Has bounding box
     @retval FALSE Has not bounding box
     */
    virtual bool HasBBox()
    {
      return true;
    }

    /** Get layer type: a Layer can be of different types: plot, lines, axis, info boxes, etc.
     @return An mpLayerType indicating layer type
     @sa mpLayer::GetLayerType */
    mpLayerType GetLayerType() const
    {
      return m_type;
    }

    /** Get layer subtype: each layer type can have several flavors.
     @return An integer indicating layer subtype
     @sa mpLayer::GetLayerSubType */
    int GetLayerSubType() const
    {
      return m_subtype;
    }

    /** Set the layer's subtype in caller variable, and return true if the layer is of type "typeOfInterest"
     @param typeOfInterest
     @param subtype
     @sa mpLayer::IsLayerType
     */
    virtual bool IsLayerType(const mpLayerType typeOfInterest, int *subtype)
    {
      *subtype = m_subtype;
      return (m_type == typeOfInterest);
    }

    /** Get inclusive left border of bounding box.
     @return Value
     */
    virtual double GetMinX()
    {
      return -1.0;
    }

    /** Get inclusive right border of bounding box.
     @return Value
     */
    virtual double GetMaxX()
    {
      return 1.0;
    }

    /** Get inclusive bottom border of bounding box.
     @return Value
     */
    virtual double GetMinY()
    {
      return -1.0;
    }

    /** Get inclusive top border of bounding box.
     @return Value
     */
    virtual double GetMaxY()
    {
      return 1.0;
    }

    /** Plot given view of layer to the given device context.
     An implementation of this function has to transform layer coordinates to
     wxDC coordinates based on the view parameters retrievable from the mpWindow
     passed in \a w.
     Note that the public methods of mpWindow: x2p,y2p and p2x,p2y are already provided
     which transform layer coordinates to DC pixel coordinates, and <b>user code should rely
     on them</b> for portability and future changes to be applied transparently, instead of
     implementing the following formulas manually.

     The passed device context \a dc has its coordinate origin set to the top-left corner
     of the visible area (the default). The coordinate orientation is as shown in the
     following picture:
     <pre>
     (wxDC origin 0,0)
     x-------------> ascending X ----------------+
     |                                           |
     |                                           |
     V ascending Y                               |
     |                                           |
     |                                           |
     |                                           |
     +-------------------------------------------+  <-- right-bottom corner of the mpWindow visible area.
     </pre>
     Note that Y ascends in downward direction, whereas the usual vertical orientation
     for mathematical plots is vice versa. Thus Y-orientation will be swapped usually,
     when transforming between wxDC and mpLayer coordinates. This change of coordinates
     is taken into account in the methods p2x, p2y, x2p, y2p.

     <b> Rules for transformation between mpLayer and wxDC coordinates </b>
     @code
     dc_X = (layer_X - mpWindow::GetPosX()) * mpWindow::GetScaleX()
     dc_Y = (mpWindow::GetPosY() - layer_Y) * mpWindow::GetScaleY() // swapping Y-orientation

     layer_X = (dc_X / mpWindow::GetScaleX()) + mpWindow::GetPosX() // scale guaranteed to be not 0
     layer_Y = mpWindow::GetPosY() - (dc_Y / mpWindow::GetScaleY()) // swapping Y-orientation
     @endcode

     @param dc Device context to plot to.
     @param w  View to plot. The visible area can be retrieved from this object.
     @sa mpWindow::p2x, mpWindow::p2y, mpWindow::x2p, mpWindow::y2p
     */
    void Plot(wxDC &dc, mpWindow &w);

    /** Set layer name
     @param name Name, will be copied to internal class member
     */
    void SetName(const wxString &name)
    {
      m_name = name;
    }

    /** Get layer name.
     @return Name
     */
    const wxString& GetName() const
    {
      return m_name;
    }

    /** Set layer font
     @param font Font, will be copied to internal class member
     */
    void SetFont(const wxFont &font)
    {
      m_font = font;
    }

    /** Get font set for this layer.
     @return Font
     */
    const wxFont& GetFont() const
    {
      return m_font;
    }

    /** Set layer font foreground colour
     @param colour
     */
    void SetFontColour(const wxColour &colour)
    {
      m_fontcolour = colour;
    }

    /** Get font foreground colour set for this layer.
     @return colour
     */
    const wxColour& GetFontColour() const
    {
      return m_fontcolour;
    }

    /** Set layer pen
     @param pen Pen, will be copied to internal class member
     */
    void SetPen(const wxPen &pen)
    {
      m_pen = pen;
    }

    /** Get pen set for this layer.
     @return const current Pen
     */
    const wxPen& GetPen() const
    {
      return m_pen;
    }

    /** Set layer brush
     @param brush brush, will be copied to internal class member  */
    void SetBrush(const wxBrush &brush)
    {
      if (brush == wxNullBrush)
        m_brush = *wxTRANSPARENT_BRUSH;
      else
        m_brush = brush;
    }

    /** Set layer brush
     @param colour colour of the brush
     @param style style among wxBrushStyle enumeration. Default solid */
    void SetBrush(const wxColour &colour, enum wxBrushStyle style = wxBRUSHSTYLE_SOLID)
    {
      m_brush.SetColour(colour);
      m_brush.SetStyle(style);
    }

    /** Get brush set for this layer.
     @return const current brush. */
    const wxBrush& GetBrush() const
    {
      return m_brush;
    }

    /** Set Name visibility.
     @param show visibility bool. */
    void SetShowName(const bool show)
    {
      m_showName = show;
    }

    /** Get Name visibility.
     @return \a true if visible */
    bool GetShowName() const
    {
      return m_showName;
    }

    /** Set Draw mode: inside or outside margins. Default is outside (TRUE), which allows the layer to draw up to the mpWindow border.
     @param drawModeOutside The draw mode to be set */
    void SetDrawOutsideMargins(const bool drawModeOutside)
    {
      m_drawOutsideMargins = drawModeOutside;
    }

    /** Get Draw mode: inside or outside margins.
     @return The draw mode */
    bool GetDrawOutsideMargins() const
    {
      return m_drawOutsideMargins;
    }

    /** Get a small square bitmap filled with the colour of the pen used in the layer.
     Useful for creating legends or similar reference to the layers.
     @param side side length in pixels
     @return a wxBitmap filled with layer's colour */
    wxBitmap GetColourSquare(int side = 16);

    /** Is this layer visible?
     @return \a true if visible */
    bool IsVisible() const
    {
      return m_visible;
    }

    /** Sets layer visibility.
     @param show visibility bool. */
    virtual void SetVisible(const bool show)
    {
      m_visible = show;
    }

    /** Checks whether the layer is tractable or not.
     @return \a true if visible */
    bool IsTractable() const
    {
      return m_tractable;
    }

    /** Sets layer tractability.
     @param track tractability bool. */
    virtual void SetTractable(const bool track)
    {
      m_tractable = track;
    }

    /** Set X/Y alignment.
     @param align alignment */
    void SetAlign(const int align)
    {
      m_flags = align;
    }

    /** Get X/Y alignment.
     @return align alignment */
    int GetAlign() const
    {
      return m_flags;
    }

    /** Set what we do with the object associated with the layer when we delete the layer.
     @param canDelete if true then the object associated to the layer can be deleted */
    void SetCanDelete(const bool canDelete)
    {
      m_CanDelete = canDelete;
    }

    /** Retreive what we do with the object associated with the layer when we delete the layer.
     @return true if we can delete the object*/
    bool GetCanDelete(void) const
    {
      return m_CanDelete;
    }

    /** Get the ZIndex of the plot.
     @return m_ZIndex*/
    mpLayerZOrder GetZIndex(void) const
    {
      return m_ZIndex;
    }

  protected:
    const mpLayerType m_type;   //!< Layer type mpLAYER_*
    mpWindow* m_win = nullptr;  //!< The wxWindow handle not yet available
    int m_subtype = -1;         //!< Layer sub type, set in constructors
    wxFont m_font;              //!< Layer's font
    wxColour m_fontcolour;      //!< Layer's font foreground colour
    wxPen m_pen;                //!< Layer's pen. Default Colour = Black, width = 1, style = wxPENSTYLE_SOLID
    wxBrush m_brush;            //!< Layer's brush. Default wxTRANSPARENT_BRUSH
    wxString m_name = "";       //!< Layer's name
    bool m_showName = false;            //!< States whether the name of the layer must be shown. Default : false
    bool m_drawOutsideMargins = false;  //!< Select if the layer should draw only inside margins or over all DC. Default : false
    bool m_visible = true;              //!< Toggles layer visibility. Default : true
    bool m_tractable = false;           //!< Is the layer tractable. Default : false
    int m_flags = mpALIGN_SE;           //!< Holds label alignment. Default : mpALIGN_SW for series and mpALIGN_CENTER for scale
    mpRect m_plotBoundaries;            //!< The boundaries for plotting curve calculated by mpWindow
    bool m_CanDelete = true;            //!< Is the layer can be deleted. Default : true
    mpLayerZOrder m_ZIndex = mpZIndex_BACKGROUND;     //!< The index in Z-Order

    /** Initialize the context
     */
    void UpdateContext(wxDC &dc) const;

    /**
     * Pure virtual method to plot the layer.
     * Must be overridden and implemented by derived classes.
     */
    virtual void DoPlot(wxDC &dc, mpWindow &w) = 0;

    /**
     * If we need to do something before plot like reinitialize some parameters ...
     * Return true by default that mean that we can continue next operation
     */
    virtual bool DoBeforePlot()
    {
      return true;
    }

    /**
     * Test if we are in log axis and if true return the log of the values
     * @param x
     * @param y
     * @param yAxisID Y axis ID
     */
    void CheckLog(double *x, double *y, int yAxisID);

  private:
    bool m_busy = false;  //!< Test if we are busy (plot operation)
    mpLayer() = delete;   // default ctor not implemented/permitted

  DECLARE_DYNAMIC_CLASS_MATHPLOT(mpLayer);
};

//-----------------------------------------------------------------------------
// mpInfoLayer
//-----------------------------------------------------------------------------

/** @class mpInfoLayer
 @brief Base class to create small rectangular info boxes
 mpInfoLayer is the base class to create a small rectangular info box in transparent overlay over plot layers.
 It is used to implement objects like legends.
 */
class WXDLLIMPEXP_MATHPLOT mpInfoLayer: public mpLayer
{
  public:
    /** Default constructor. */
    mpInfoLayer();

    /** Complete constructor.
     @param pos Sets the initial position in percent of the rectangle of the layer.
     @param brush pointer to a fill brush. Default is transparent
     @param location to place in the margin or free */
    explicit mpInfoLayer(wxPoint pos, const wxBrush &brush = *wxTRANSPARENT_BRUSH, mpLocation location = mpMarginUser);

    /** Destructor */
    ~mpInfoLayer() override;

    /** Sets layer visibility.
     @param show visibility bool. */
    void SetVisible(bool show) override;

    /** Update the content of the info box. Should be overridden by derived classes.
     Update may behave in different ways according to the type of event which called it.
     @param w parent mpWindow from which to obtain informations
     @param event The event which called the update. */
    virtual void UpdateInfo(mpWindow &w, wxEvent &event);

    /** mpInfoLayer has not bounding box. @sa mpLayer::HasBBox
     @return always \a FALSE */
    bool HasBBox() override
    {
      return false;
    }

    /** Just delete the bitmap of the info. Not used since background bitmap is no longer needed
     * Just keep to not break compatability with overridden functions*/
    [[deprecated("Use Show() instead")]]
    virtual void ErasePlot(wxDC&, mpWindow&) {};

    /** Is given point inside the info box rectangle?
     @param point The point to be checked
     @return \a true if the point is inside the bounding box */
    virtual bool Inside(const wxPoint &point);

    /** Move the layer rectangle by given pixel deltas.
     @param delta The wxPoint container for delta coordinates along x and y. Units are in pixels.
     @param w Parent mpWindow from which to obtain information */
    virtual void Move(wxPoint delta, mpWindow &w);

    /** Update the rectangle reference point. Used by internal methods of mpWindow to correctly move mpInfoLayers. */
    virtual void UpdateReference();

    /** Get the position of the upper left corner of the box (in pixels)
     @return Rectangle's upper-left position */
    wxPoint GetPosition() const
    {
      return m_dim.GetPosition();
    }

    /** Set the position in percent of the upper left corner of the box
     @param pos the position in pourcent of the upper left corner of the box */
    void SetInitialPosition(const wxPoint pos)
    {
      m_relX = pos.x / 100.0;
      m_relY = pos.y / 100.0;
    }

    /** Get the size of the box (in pixels)
     @return The rectangle size */
    wxSize GetSize() const
    {
      return m_dim.GetSize();
    }

    /** Get the current rectangle coordinates.
     @return The info layer rectangle */
    const wxRect& GetRectangle() const
    {
      return m_dim;
    }

    /** Set the location of the mpInfoLayer box
     */
    void SetLocation(const mpLocation location)
    {
      m_location = location;
    }

    /** Return the location of the mpInfoLayer box
     @return location */
    mpLocation GetLocation() const
    {
      return m_location;
    }

  protected:
    wxRect m_dim = wxRect(0, 0, 1, 1);  //!< The bounding rectangle of the mpInfoLayer box (may be resized dynamically by the Plot method).
    wxBitmap* m_info_bmp;   //!< The bitmap that contain the info
    wxPoint m_reference;    //!< Holds the reference point for movements
    double m_relX;          //!< Box X position relative window, used to rescale the info box position when the window is resized.
    double m_relY;          //!< Box Y position relative window, used to rescale the info box position when the window is resized.
    mpLocation m_location;  //!< Location of the box in the margin. Default mpMarginNone = use coordinates

    /** Plot method. Can be overridden by derived classes.
     @param dc the device content where to plot
     @param w the window to plot
     @sa mpLayer::Plot */
    void DoPlot(wxDC &dc, mpWindow &w) override;

    /** Compute the dimensions and position of the mpInfoLayer rectangle
     */
    void SetInfoRectangle(const mpWindow &w, int width = 0, int height = 0);

  private:

    DECLARE_DYNAMIC_CLASS_MATHPLOT(mpInfoLayer);
};

/** @class mpInfoCoords
 @brief Implements an overlay box which shows the mouse coordinates in plot units.
 When mouse is moved over the mpWindow with an active mpInfoCoords layer,
 the mouse coordinates (in mpWindow units, not pixels) are continuously reported inside the layer box. */
class WXDLLIMPEXP_MATHPLOT mpInfoCoords: public mpInfoLayer
{
  public:
    /** Default constructor */
    mpInfoCoords();

    /** Limited constructor */
    explicit mpInfoCoords(mpLocation location);

    /** Complete constructor, setting initial rectangle and background brush.
     @param pos The initial position in percent of the rectangle.
     @param brush The wxBrush to be used for box background: default is transparent
     @param location to place in the margin or free */
    explicit mpInfoCoords(wxPoint pos, const wxBrush &brush = *wxTRANSPARENT_BRUSH, mpLocation location = mpMarginUser);

    /** Default destructor */
    ~mpInfoCoords() override = default;

    /** Type of info coordinates to be displayed (axis, closest series, or all series) */
    enum infoCoordType
    {
      infoCoord_axis,             //!< Show axis coordinates at mouse position
      infoCoord_closestSeries,    //!< Show the X and Y value of the closest series
      infoCoord_allSeries         //!< Show the Y-values of all series that intersect with a vertical line drawn at the mouse position
    };

    /** Update the content of the info box. Used to update coordinates.
     @param w parent mpWindow from which to obtain information
     @param event The event which called the update. */
    void UpdateInfo(mpWindow &w, wxEvent &event) override;

    /** Just delete the bitmap of the info. Not used since background bitmap is no longer needed
     * Just keep to not break compatability with overridden functions*/
    [[deprecated("Use Show() instead")]]
    void ErasePlot(wxDC&, mpWindow&) override {}; // cppcheck-suppress uselessOverride

    /** Set if info coords shall be shown or hidden
    @param show Set if shall be shown */
    void Show(const bool show)
    {
      m_show = show;
    }

    /** Get shown status
     @return Indicate if shall be shown */
    bool IsShown() const
    {
      return m_show;
    }

    /** Check conditions if info coords shall be shown or not
    @param plotArea Area where info coors is allowed to be rendered
    @param mousePos Position of mouse in plot window
    @return Indicate if shall be shown */
    bool ShouldBeShown(const wxRect plotArea, const wxPoint mousePos) const
    {
      return IsVisible() && (GetDrawOutsideMargins() || plotArea.Contains(mousePos));
    }

    /** Set X axis label view mode.
     @param mode mpLabel_AUTO for normal labels, mpLabel_TIME for time axis in hours, minutes, seconds.
     @param time_conv set time format Local or UTC */
    void SetLabelMode(const mpLabelType mode, const unsigned int time_conv = MP_X_RAWTIME)
    {
      m_labelType = mode;
      m_timeConv = time_conv;
    }

    /** Set the series coordinates of the mouse position (if tractable set)
     */
    [[deprecated("Deprecated, use SetInfoCoordType instead")]]
    void SetSeriesCoord(const bool show)
    {
      m_infoCoordType = show ? infoCoord_closestSeries : infoCoord_axis;
    }
    
    /** Set the type of info coordinates to be displayed (axis, closest series, or all series)
     @param type The type of info coordinates to be displayed (axis, closest series, or all series)
     */
    void SetInfoCoordType(const infoCoordType type)
    {
      m_infoCoordType = type;
    }
    
    /** Get the type of info coordinates to be displayed (axis, closest series, or all series)
     @return The type of info coordinates to be displayed (axis, closest series, or all series)
     */
    infoCoordType GetInfoCoordType() const
    {
      return m_infoCoordType;
    }

    /** Get string describing mouse position. Override in your derived class to customize mpInfoCoords display.
    @param w parent mpWindow from which to obtain information
    @param xVal the X mouse position
    @param yValList Values of Y. If m_series_coord is used, only one value of the closest serie is supplied,
    otherwise mouse position for each Y-axis is supplied */
    virtual wxString GetInfoCoordsText(mpWindow &w, double xVal, std::unordered_map<int, double> yValList);

    /** Draw the content of info coords to plot
     @param dc the device context where to plot
     @param w the window to plot */
    void DrawContent(wxDC &dc, mpWindow &w);

  protected:
    bool m_show;                          //!< Indicates if magnet shall be shown in plot
    wxString m_content = "";              //!< string holding the coordinates to be drawn.
    mpLabelType m_labelType;              //!< Label formatting mode used for the X coordinate display.
    unsigned int m_timeConv;              //!< Time conversion mode used when formatting date/time X values.
    wxCoord m_mouseX;                     //!< Last mouse X position in window pixel coordinates.
    wxCoord m_mouseY;                     //!< Last mouse Y position in window pixel coordinates.
    infoCoordType m_infoCoordType;        //!< Type of info coordinates to be displayed (axis, closest series, or all series).
    std::vector<wxColor> m_seriesColors;  //!< Colors of the series in the order they were added to the mpWindow.

    /** Plot method.
     @param dc the device content where to plot
     @param w the window to plot
     @sa mpLayer::Plot */
    void DoPlot(wxDC &dc, mpWindow &w) override;

  private:

    DECLARE_DYNAMIC_CLASS_MATHPLOT(mpInfoCoords);
};

/** @class mpInfoLegend
 @brief Implement the legend to be added to the plot
 This layer allows you to add a legend to describe the plots in the window. The legend uses
 the layer name as a label, and displays only layers of type mpLAYER_PLOT. */
class WXDLLIMPEXP_MATHPLOT mpInfoLegend: public mpInfoLayer
{
  public:
    /** Default constructor */
    mpInfoLegend();

    /** Complete constructor, setting initial rectangle and background brush.
     @param pos The initial position in percent of the rectangle.
     @param brush The wxBrush to be used for box background: default is transparent
     @param location to place in the margin or free
     @sa mpInfoLayer::mpInfoLayer */
    explicit mpInfoLegend(wxPoint pos, const wxBrush &brush = *wxWHITE_BRUSH, mpLocation location = mpMarginUser);

    /**  Default destructor */
    ~mpInfoLegend() override = default;

    /** Set item mode (the element on the left of text representing the plot line may be line, square, or line with symbol).
     * @param mode Item draw mode: mpLegendLine, mpLegendSquare, or mpLegendSymbol. */
    void SetItemMode(const mpLegendStyle mode)
    {
      m_item_mode = mode;
      m_needs_update = true;
    }

    /// Get the current legend item drawing mode.
    mpLegendStyle GetItemMode() const
    {
      return m_item_mode;
    }

    /** Set item direction (may be vertical or horizontal)
     * @param mode Item direction mode: mpVertical or mpHorizontal. */
    void SetItemDirection(const mpLegendDirection mode)
    {
      m_item_direction = mode;
      m_needs_update = true;
    }

    /// Get the current legend item layout direction.
    mpLegendDirection GetItemDirection() const
    {
      return m_item_direction;
    }

    /// Mark the legend bitmap as needing regeneration.
    void SetNeedUpdate()
    {
      m_needs_update = true;
    }

    /** Set if dragged series shall be shown or hidden
    @param active Set if shall be shown */
    void ShowDraggedSeries(const bool active)
    {
      m_showDraggedSeries = active;
    }

    /** Get shown status of dragged series
     @return Indicate if dragged series shall be shown */
    bool IsDraggedSeriesShown() const
    {
      return m_showDraggedSeries;
    }

    /** Enables to show series values in the legend
     @param enable Set true to enable series values */
    void EnableSeriesValues(const bool enable)
    {
      m_enableSeriesValues = enable;
      m_maxSeriesValueWidth = 0;
    }

    /** Check if series values is enabled in legend
     @return True if series values is enabled */
    bool IsSeriesValuesEnabled() const
    {
      return m_enableSeriesValues;
    }

    /** Check if series values should be shown in plot, depending on where mouse is
     @param plotArea Area of the plot
     @param mousePos Current mouse position */
    bool SeriesValuesShouldBeShown(const wxRect plotArea, const wxPoint mousePos) const
    {
      return m_enableSeriesValues && plotArea.Contains(mousePos);
    }

    /** Set if the series values shall be drawn to the plot
     @param show Set if shall be shown or not */
    void ShowSeriesValues(const bool show)
    {
      m_showSeriesValues = show;
    }

    /** Indicates if series values shall be shown
     @return True if series values shall be shown */
    bool IsSeriesValuesShown() const
    {
      return m_showSeriesValues && IsVisible();
    }

    /** Set if the intersection of the series with the vertical cursor shall be indicated
     @param enable Set if enabled */
    void IndicateSeriesIntersection(const bool enable)
    {
      m_indicateSeriesIntersection = enable;
    }

    /** Make the vertical cursor follow the mouse position.
     *  No position is needed in this mode. */
    void SetVerticalCursorFollowMouse();

    /** Place the vertical cursor at a fixed position and show the series values.
     *  @param posX Fractional x position in the plot area, clamped to [0, 1] */
    void SetVerticalCursorFixed(double posX);

    /// Enumeration for vertical cursor mode, which determines how the vertical cursor is positioned for series intersection indication.
    enum VerticalCursorMode
    {
       CursorMode_mouse, //!< Vertical cursor is at mouse position
       CursorMode_fixed  //!< Vertical cursor is at fixed position
    };

    /** Get the current vertical cursor mode.
     *  @return Cursor mode */
    VerticalCursorMode GetVerticalCursorMode() const
    {
      return m_verticalCursorMode;
    }

    /** Get the current x position (in pixels) of the vertical cursor.
     *  Defined out-of-line in mathplot.cpp because it dereferences mpWindow,
     *  which is only forward-declared at this point in the header. */
    wxCoord GetVerticalCursorX() const;

    /** Checks if mouse is inside legend and if it hovers the header or any of the series
     * If a series is hovered, return its index. If the header is hovered, return HitHeader,
     * otherwise return HitNone
     * @param mousePos The mouse position
     * @return Index of series or header hit. Return -1 if we are outside the legend */
    int GetLegendHitRegion(wxPoint mousePos);

    /** When a series is being dragged, draw a rectangle with its name at the mouse cursor.
     *  Will draw directly to dc via Blit to make it responsive, and also makes sure that
     *  no dragging tail stays by always storing and restoring a clean background
     *  @param dc the device context where to plot
     *  @param w Parent mpWindow from which to obtain information
     */
    void DrawDraggedSeries(wxDC& dc, const mpWindow &w) const;

    /** Draw the content of info legend to plot
     * @param dc the device context where to plot
     * @param w Parent mpWindow from which to obtain information */
    void DrawContent(wxDC &dc, mpWindow &w);

    /** Clear the dragged series rectangle from the plot and restores axis hovering indication
     * @param w the window to plot */
    static void RestoreAxisHighlighting(const mpWindow &w);

    /// Return codes for GetLegendHitRegion() if no series was hit
    enum HitCode : int
    {
      HitNone   = -1,
      HitHeader = -2
    };

    mpFunction* m_selectedSeries = nullptr;               //!< the series currently selected/clicked by the user
    mpOptional_int m_lastHoveredAxisID = std::nullopt;    //!< last axis ID that was hovered when dragging series

  protected:
    mpLegendStyle m_item_mode;          //!< Visual style used for each legend entry.
    mpLegendDirection m_item_direction; //!< Layout direction used when arranging legend entries.
    bool m_showDraggedSeries;           //!< Indicate if series that has been gripped with mouse shall be drawn
    wxString m_headerString = wxString::FromUTF8("≡");  //!< "Hamburger" symbol used for grip the legend

    /** Plot method.
     @param dc the device context where to plot
     @param w the window to plot
     @sa mpLayer::Plot */
    void DoPlot(wxDC &dc, mpWindow &w) override;

  private:
    /// Detail of legend component for an individual plot
    struct LegendDetail
    {
      unsigned int layerIdx; //!< index of the mpPlot in the layer list
      wxCoord legendEnd;     //!< right side (if horizontal) or bottom side (if vertical) of the
                             //!< area occupied by the function name and decoration
    };
    std::vector<LegendDetail> m_LegendDetailList; //!< list (well, vector) of details for each individual plot's legend component
    wxCoord m_headerEnd;                          //!< End position of header row in box, used to check if header has been clicked
    bool m_needs_update;                          //!< Do we need to redraw the legend bitmap? Set when a plot function changes (name, visibility, add or remove)
    int m_maxSeriesValueWidth;                    //!< Keep track of the widest series value text
    bool m_enableSeriesValues;                    //!< Enables to show series values in legend
    bool m_showSeriesValues;                      //!< Shall series values be drawn to plot
    bool m_indicateSeriesIntersection;            //!< Shall we indicate the intersection of the series and the vertical cursor with a circle marker
    VerticalCursorMode m_verticalCursorMode;      //!< How shall we position the vertical cursor for series intersection indication (at mouse or at fixed position)
    double m_verticalCursorPosX;                  //!< X position of the vertical cursor relative to the plot area (0 = left, 1 = right). Only used if m_verticalCursorMode is CursorMode_fixed.

    /**
     * Create/update the bitmap image of this legend.
     * This operation must be done when:
     * - we change the direction of the legend
     * - we change the decoration (line or square)
     * - a name of a plot has changed
     * - the visibility of a plot has changed
     * - a plot is added or removed
     * The call of this function is triggered by the boolean m_needs_update
     */
    void UpdateBitmap(wxDC &dc, mpWindow &w);

    /**
     * Calculates the largest label (series name) width of all series
     * that is drawn to the legend
     * @param dc  The device context where to plot
     * @param w   Parent mpWindow from which to obtain information
     *
     * @return Max label width
     */
    int GetMaxLabelWidth(wxDC &dc, mpWindow &w) const;

    /**
     * Draws the current series value next to a legend entry and returns the
     * updated label width including the value text.
     *
     * The displayed value is retrieved from the series at the current mouse
     * X-position in plot coordinates. The function also updates the cached
     * maximum value text width to keep the legend size stable when displayed
     * values change length.
     *
     * @param dc             Device context used for text measurement and drawing.
     * @param w              Plot window used for coordinate conversion.
     * @param functionLayer  Plot function associated with the legend entry.
     * @param posX           X-position of the legend label text.
     * @param posY           Y-position of the legend entry.
     * @param labelHeight    Height of the legend label text.
     * @param labelWidth     Width of the legend label text.
     * @param maxLabelWidth  Maximum label width among all legend entries.
     *
     * @return Updated label width including the rendered series value text.
     */
    int DrawSeriesValue(wxDC& dc, const mpWindow& w, mpFunction& function, int posX, int posY, int labelHeight, int labelWidth, int maxLabelWidth);

    /** Draws a vertical cursor line at the current mouse position or at a fixed position, depending on the vertical cursor mode.
     *  @param dc the device context where to plot
     *  @param w Parent mpWindow from which to obtain information
     */
    void DrawVerticalCursor(wxDC &dc, mpWindow &w);

  private:
    DECLARE_DYNAMIC_CLASS_MATHPLOT(mpInfoLegend);
};

//-----------------------------------------------------------------------------
// mpLayer implementations - functions
//-----------------------------------------------------------------------------


/** @name mpLayer implementations - functions
 * @{
 */

/** Plot layer implementing an abstract function plot class.
 */
class WXDLLIMPEXP_MATHPLOT mpFunction: public mpLayer
{
  public:
    /** Full constructor.
     @param layerType the top level type of the function (should be always #mpLAYER_PLOT)  @sa mpLayerType
     @param name  Label of the function
     @param yAxisID ID of the y axis (default 0, the first y axis)
     */
		explicit mpFunction(mpLayerType layerType = mpLAYER_PLOT, const wxString &name = wxEmptyString, unsigned int yAxisID = 0);

    /** Set the 'continuity' property of the layer. True: draws a continuous line. False: draws separate points (default).
     * @sa GetContinuity
     */
    void SetContinuity(const bool continuity)
    {
      m_continuous = continuity;
    }

    /** Gets the 'continuity' property of the layer.
     * @sa SetContinuity
     */
    bool GetContinuity() const
    {
      return m_continuous;
    }

    /** Set step for plot.
     @param step */
    void SetStep(const unsigned int step)
    {
      m_step = step;
    }

    /** Get step for plot.
     @return step*/
    unsigned int GetStep() const
    {
      return m_step;
    }

    /** Set symbol.
     @param symbol (choose between mps...) */
    void SetSymbol(const mpSymbol symbol)
    {
      m_symbol = symbol;
    }

    /** Get symbol.
     @return symbol */
    mpSymbol GetSymbol() const
    {
      return m_symbol;
    }

    /** Set symbol size.
     @param size  */
    void SetSymbolSize(const int size)
    {
      m_symbolSize = size;
    }

    /** Get symbol size.
     @return size  */
    int GetSymbolSize() const
    {
      return m_symbolSize;
    }

    /** Draw a symbol in place of point.
     @return true if a symbol was drawn (false if m_symbol is mpsNone)
     */
    virtual bool DrawSymbol(wxDC &dc, wxCoord x, wxCoord y);

    /** Get Y value of series at specified X.
     @return Y value if x is within series range, std::nullopt otherwise
     */
    std::optional<double> GetSeriesValue(double xValue);

    /**
     * Get the ID of the Y axis used by the function
     */
    int GetYAxisID() const
    {
      return m_yAxisID;
    }

    /**
     * Set the ID of the Y axis used by the function
     * @param yAxisID: the y-axis ID
     */
    void SetYAxisID(const unsigned int yAxisID)
    {
      m_yAxisID = yAxisID;
    }

    /** Set the visibility of the name of the function in the legend despite the visibility of the function in the plot
     * @param alwaysVisible if true, name is always visible in the legend
     */
    void SetLegendIsAlwaysVisible(const bool alwaysVisible)
    {
      m_LegendIsAlwaysVisible = alwaysVisible;
    }

    /** Get the visibility of the legend.
     * @return the visibility of the legend
     */
    bool GetLegendIsAlwaysVisible() const
    {
      return m_LegendIsAlwaysVisible;
    }

    /** Enables auto step which is used to plot a maximum nuber of
     * points at a time to the plot no matter zoom level
     * @param enable Enables auto step */
    void SetAutoStep(const bool enable)
    {
      m_autoStep = enable;
    }

    /** Get if auto stop is enabled
     * @return True if auto step is enabled */
    bool GetAutoStep() const
    {
      return m_autoStep;
    }

    /** Set how many points that is allowed to be drawn at a time.
     * Reduce to speed up plotting
     * @param nOfPoints The maximum number of points to plot */
    void SetMaxNOfPoints(const size_t nOfPoints)
    {
      m_maxNOfPoints = nOfPoints;
    }

    /** Get maximum number of points to plot
     * @return Maximum number of points */
    size_t GetMaxNOfPoints() const
    {
      return m_maxNOfPoints;
    }

  protected:
    bool m_continuous;            //!< Specify if the layer will be plotted as a continuous line or a set of points. Default false
    mpSymbol m_symbol;            //!< A symbol for the plot in place of point. Default mpNone
    int m_symbolSize;             //!< Size of the symbol. Default 6
    unsigned int m_step;          //!< Step to get point to be draw. Default : 1
    int m_yAxisID;                //!< The ID of the Y axis used by the function. Equal 0 if no axis.
    bool m_LegendIsAlwaysVisible; //!< If true, the name is visible in the legend despite the visibility of the function. Default false
    bool m_autoStep;              //!< Calculates m_step automatically based on how many points you want to draw
    size_t m_maxNOfPoints;        //!< Maximum number of points to draw to screen

  private:
    DECLARE_DYNAMIC_CLASS_MATHPLOT(mpFunction);
};

/** Abstract class providing a line.
 */
class WXDLLIMPEXP_MATHPLOT mpLine: public mpFunction
{
  public:
    /**
     * Implement a line.
     * This class do nothing. Used for mpHorizontalLine and mpVerticalLine
     * @param value default value for the line
     * @param pen the pen object to draw the line (default a green pen)
     */
		explicit mpLine(double value, const wxPen &pen = *wxGREEN_PEN);

    // We don't want to include line (horizontal or vertical) in BBox computation
    bool HasBBox() override
    {
      return false;
    }

    /** Get the x or y coordinates of the line
     @return x or y coordinates
     */
    double GetValue() const
    {
      return m_value;
    }

    /** Set x or y value
     @param value the value for the x or y coordinates of the line
     */
    void SetValue(const double value)
    {
      m_value = value;
    }

    /** Is it a horizontal line?
     * @return true if the line is horizontal
     */
    bool IsHorizontal(void) const
    {
      return m_IsHorizontal;
    }

  protected:
    double m_value;        //!< The x or y coordinates of the line
    bool m_IsHorizontal;   //!< Is the line horizontal? Default false

  private:
    DECLARE_DYNAMIC_CLASS_MATHPLOT(mpLine);
};

/** Abstract class providing an horizontal line.
 */
class WXDLLIMPEXP_MATHPLOT mpHorizontalLine: public mpLine
{
  public:
    /**
     * Draw a horizontal line
     * @param yvalue the y-coordinate of the horizontal line
     * @param pen the pen object to draw the line (default a green pen)
     * @param yAxisID ID of the y axis (default 0, the first y axis)
     */
		explicit mpHorizontalLine(double yvalue, const wxPen &pen = *wxGREEN_PEN, unsigned int yAxisID = 0);

    /** Set y
     @param yvalue
     */
    void SetYValue(const double yvalue)
    {
      SetValue(yvalue);
    }

  protected:

    void DoPlot(wxDC &dc, mpWindow &w) override;

  private:
    DECLARE_DYNAMIC_CLASS_MATHPLOT(mpHorizontalLine);
};

/** Abstract class providing an vertical line.
 */
class WXDLLIMPEXP_MATHPLOT mpVerticalLine: public mpLine
{
  public:
    /**
     * Draw a vertical line
     * @param xvalue the x-coordinate of the vertical line
     * @param pen the pen object to draw the line (default a green pen)
     */
		explicit mpVerticalLine(double xvalue, const wxPen &pen = *wxGREEN_PEN);

    /** Set x
     @param xvalue
     */
    void SetXValue(const double xvalue)
    {
      SetValue(xvalue);
    }

  protected:

    void DoPlot(wxDC &dc, mpWindow &w) override;

  private:
    DECLARE_DYNAMIC_CLASS_MATHPLOT(mpVerticalLine);
};

/** Abstract base class providing plot and labeling functionality for functions F:X->Y.<br>
 Override mpFX::GetY to implement a function.<br>
 Override mpFX::GetMinY and mpFX::GetMaxY to provide min and max Y range<br>
 Optionally implement a constructor and pass a name (label) and a label alignment
 to the constructor mpFX::mpFX. If the layer name is empty, no label will be plotted.
 */
class WXDLLIMPEXP_MATHPLOT mpFX: public mpFunction
{
  public:
    /** @param name  Label of the function
     @param flags Label alignment, pass one of #mpALIGN_RIGHT, #mpALIGN_CENTERY, #mpALIGN_LEFT.
     @param yAxisID ID of the y axis (default 0, the first y axis)
     */
    mpFX(const wxString &name = wxEmptyString, int flags = mpALIGN_RIGHT, unsigned int yAxisID = 0);

    /** Get function value for argument.
     Override this function in your implementation.
     @param x Argument
     @return Function value
     */
    virtual double GetY(double x) = 0;

    /**
     * Get function value with log if necessary
     * Call DefineDoGetY() function if pDoGetY pointer is not defined
     * @param x Argument
     * @return Function value
     */
    double DoGetY(double x);

    /**
     * Define the good DoGetY function (with ou without log).
     * Should be not used since DoGetY() function call it automaticaly
     */
    void DefineDoGetY(void);

  protected:

     double (mpFX::*pDoGetY)(double x);  //!< Pointer to the active DoGetY Y-evaluation function.

    /** Layer plot handler.
     This implementation will plot the function in the visible area and
     put a label according to the alignment specified.
     */
    void DoPlot(wxDC &dc, mpWindow &w) override;

    /**
     * Definition of the DoGetY function without log
     * @param x Argument
     */
    double NormalDoGetY(double x);

    /**
     * Definition of the DoGetY function with log
     * @param x Argument
     */
    double LogDoGetY(double x);

  private:
    DECLARE_DYNAMIC_CLASS_MATHPLOT(mpFX);
};

/** Abstract base class providing plot and labeling functionality for functions F:Y->X.<br>
 Override mpFY::GetX to implement a function.<br>
 Override mpFY::GetMinX and mpFY::GetMaxX to provide min and max X range<br>
 Optionally implement a constructor and pass a name (label) and a label alignment
 to the constructor mpFY::mpFY. If the layer name is empty, no label will be plotted.
 */
class WXDLLIMPEXP_MATHPLOT mpFY: public mpFunction
{
  public:
    /** @param name Label of the function
     @param flags Label alignment, pass one of #mpALIGN_BOTTOM, #mpALIGN_CENTERY, #mpALIGN_TOP.
     @param yAxisID ID of the y axis (default 0, the first y axis)
     */
    mpFY(const wxString &name = wxEmptyString, int flags = mpALIGN_TOP, unsigned int yAxisID = 0);

    /** Get function value for argument.
     Override this function in your implementation.
     @param y Argument
     @return Function value
     */
    virtual double GetX(double y) = 0;

    /**
     * Get function value with log if necessary
     * Call DefineDoGetX() function if pDoGetX pointer is not defined
     * @param y Argument
     * @return Function value
     */
    double DoGetX(double y);

    /**
     * Define the good DoGetX function (with ou without log).
     * Should be not used since DoGetX() function call it automaticaly
     */
    void DefineDoGetX(void);

  protected:

    double (mpFY::*pDoGetX)(double y);  //!< Pointer to the active doGetX X-evaluation function.

    /** Layer plot handler.
     This implementation will plot the function in the visible area and
     put a label according to the aligment specified.
     */
    void DoPlot(wxDC &dc, mpWindow &w) override;

    /**
     * Definition of the DoGetX function without log
     * @param y Argument
     */
    double NormalDoGetX(double y);

    /**
     * Definition of the DoGetX function with log
     * @param y Argument
     */
    double LogDoGetX(double y);

  private:
    DECLARE_DYNAMIC_CLASS_MATHPLOT(mpFY);
};

/** Abstract base class providing plot and labeling functionality for a locus plot F:N->X,Y.
 Locus argument N is assumed to be in range 0 .. MAX_N, and implicitly derived by enumerating
 all locus values.<br>
 Override mpFXY::Rewind and mpFXY::GetNextXY to implement a locus.<br>
 Override mpFXY::GetMinX and mpFXY::GetMaxX to provide min and max X range<br>
 Override mpFXY::GetMinY and mpFXY::GetMaxY to provide min and max Y range<br>
 Optionally implement a constructor and pass a name (label) and a label alignment
 to the constructor mpFXY::mpFXY. If the layer name is empty, no label will be plotted.
 */
class WXDLLIMPEXP_MATHPLOT mpFXY: public mpFunction
{
  public:
    /** @param name  Label
     @param flags Label alignment, pass one of #mpALIGN_NE, #mpALIGN_NW, #mpALIGN_SW, #mpALIGN_SE.
     @param viewAsBar true if we plot the XY series as bar mode (default false)
     @param yAxisID ID of the y axis (default 0, the first y axis)
     */
    mpFXY(const wxString &name = wxEmptyString, int flags = mpALIGN_SW, bool viewAsBar = false, unsigned int yAxisID = 0);

    /** Rewind value enumeration with mpFXY::GetNextXY.
     Override this function in your implementation.
     */
    virtual void Rewind() = 0;

    /** Clears all the data, leaving the layer empty.
     * @sa SetData
     */
    virtual void Clear()
    {
      ;
    }

    /**
     * Return the number of points in the series
     */
    virtual size_t GetSize()
    {
      return 0;
    }

    /** Get locus value for next N.
     Override this function in your implementation.
     @param x Returns X value
     @param y Returns Y value
     @returns false when there are no more points (normally true)
     */
    virtual bool GetNextXY(double *x, double *y) = 0;

    /**
     * Get function value with log test
     * @param x x-coordinate
     * @param y y-coordinate
     * @returns false when there are no more points (normally true)
     */
    bool DoGetNextXY(double *x, double *y);

    /**
     * Switch series plot like a bar mode
     * @param asBar If true, XY series is plotted as bar
     */
    void SetViewMode(bool asBar);

    /**
     * Get the width of the bar when we plot in bar mode
     * @return the width of the bar
     */
    int GetBarWidth(void) const
    {
      return m_BarWidth;
    }

    /**
     * Get if we are in bar mode
     * @return true if XY series is plotted with bar
     */
    bool ViewAsBar(void) const
    {
      return m_ViewAsBar;
    }

  protected:

    // Data to calculate label positioning
    mpRange<int> m_drawX;    //!< Range min and max on x axis
    mpRange<int> m_drawY;    //!< Range min and max on y axis

    // Min delta between 2 x coordinate (used for view as bar)
    double m_deltaX;    //!< Min delta between 2 consecutive coordinate on x direction
    double m_deltaY;    //!< Min delta between 2 consecutive coordinate on y direction

    int m_BarWidth = 1; //!< Bar width in pixels when the XY series is drawn in bar mode.

    bool m_ViewAsBar = false;  //!< True when the XY series should be rendered as bars instead of points/lines.

    /** Layer plot handler.
     This implementation will plot the locus in the visible area and
     put a label according to the alignment specified.
     @param dc the device content where to plot
     @param w the window to plot
     */
    void DoPlot(wxDC &dc, mpWindow &w) override;

    /** Update label positioning data
     @param xnew New x coordinate
     @param ynew New y coordinate
     */
    void UpdateViewBoundary(wxCoord xnew, wxCoord ynew);

  private:
    DECLARE_DYNAMIC_CLASS_MATHPLOT(mpFXY);
};

//-----------------------------------------------------------------------------
// mpFXYVector - provided by Jose Luis Blanco
//-----------------------------------------------------------------------------

/** A class providing graphs functionality for a 2D plot (either continuous or a set of points), from vectors of data.
 This class can be used directly, the user does not need to derive any new class. Simply pass the data as two vectors
 with the same length containing the X and Y coordinates to the method SetData.

 To generate a graph with a set of points, call
 \code
 layerVar->SetContinuity(false)
 \endcode

 or

 \code
 layerVar->SetContinuity(true)
 \endcode

 to render the sequence of coordinates as a continuous line.

 (Added: Jose Luis Blanco, AGO-2007)
 */
class WXDLLIMPEXP_MATHPLOT mpFXYVector: public mpFXY
{
  public:
    /** @param name  Label
     @param flags Label alignment, pass one of #mpALIGN_NE, #mpALIGN_NW, #mpALIGN_SW, #mpALIGN_SE.
     @param viewAsBar true if we plot the XY series as bar mode (default false)
     @param yAxisID ID of the y axis (default 0, the first y axis)
     */
		explicit mpFXYVector(const wxString &name = wxEmptyString, int flags = mpALIGN_SW, bool viewAsBar = false, unsigned int yAxisID = 0);

    /** destrutor
     * Note: Default destructor relies on RAII: std::vector destructors automatically release all allocated memory.
     * So, no need to call Clear()
     */
    ~mpFXYVector() override = default;

    /** Changes the internal data: the set of points to draw.
     Both vectors MUST be of the same length. This method DOES NOT refresh the mpWindow; do it manually.
     * @sa Clear
     */
    void SetData(const std::vector<double> &xs, const std::vector<double> &ys);

    /** Clears all the data, leaving the layer empty.
     * @sa SetData
     */
    void Clear() override;

    /**
     * Return the number of points in the series
     * We assume that size of m_xs equals size of m_ys
     */
    size_t GetSize() override
    {
      return m_xs.size();
    }

    /** Get read-only access to the internal X data vector */
    const std::vector<double>& GetXData() const
    {
      return m_xs;
    }

    /** Get read-only access to the internal Y data vector */
    const std::vector<double>& GetYData() const
    {
      return m_ys;
    }

    /** Add data to the internal vector. This method DOES NOT refresh the mpWindow unless updatePlot = true
     * and the added point is in bound; do it manually by calling UpdateAll() or just Fit() if we want to adjust plot
     * @param x
     * @param y
     * @param updatePlot boolean, set true to update plot. This speed the rendering because just new point is drawing.
     * @return true if limits are changed (and may need some refresh)
     */
    bool AddData(double x, double y, bool updatePlot);

    /** Set memory reserved for m_xs and m_ys
     * Note :
     * this does not modify the size of m_xs and m_ys, this is not a resize. Call Clear() to resize to 0.
     * if capacity is already superior at reserve, do nothing
     * @param reserve value of the memory reserved for m_xs and m_ys
     */
    void SetReserve(const int reserve)
    {
      m_reserveXY = reserve;
      m_xs.reserve(m_reserveXY);
      m_ys.reserve(m_reserveXY);
    }

    /** Get memory reserved for m_xs and m_ys
     * @return memory reserved for m_xs and m_ys
     */
    int GetReserve() const
    {
      return m_reserveXY;
    }

  protected:
    std::vector<double> m_xs;    //!< internal copy of the set of data on x direction
    std::vector<double> m_ys;    //!< internal copy of the set of data on y direction
    bool m_isMonotonicX;         //!< Indicates if all all X values are monotonic, i.e increasing, which enables binary search
    int m_reserveXY;             //!< Memory reserved for m_xs and m_ys. Default 1000
    size_t m_index;              //!< The internal counter for the "GetNextXY" interface
    size_t m_endIndex;           //!< The end index indicating the last point inside plot area
    mpRange<double> m_rangeX;    //!< Range min and max on x axis
    double m_lastX;              //!< Last x-coordinate point added
    mpRange<double> m_rangeY;    //!< Range min and max on y axis
    double m_lastY;              //!< Last y-coordinate point added

    /**
     * Calculates the start and end index which shall be used when iterating the data. If all X values
     * are monotonic (like a time series), the indices can be calculated using binary search
     */
    void Rewind() override;

    /** Get locus value for next N.
     Overridden in this implementation.
     @param x Returns X value
     @param y Returns Y value
     @returns false when there are no more points (normally true)
     */
    bool GetNextXY(double *x, double *y) override;

    /** Draw the point added if there is in bound
     * @param x X value
     * @param y Y value
     */
    void DrawAddedPoint(double x, double y);

    /** Returns the actual minimum X data (loaded in SetData).
     */
    double GetMinX()override
    {
      if (m_ViewAsBar)
      {
        // Make extra space for outer bars
        return m_rangeX.min - (m_deltaX / 2);
      }
      else
      {
        return m_rangeX.min;
      }
    }

    /** Returns the actual minimum Y data (loaded in SetData).
     */
    double GetMinY() override
    {
      return m_rangeY.min;
    }

    /** Returns the actual maximum X data (loaded in SetData).
     */
    double GetMaxX() override
    {
      if(m_ViewAsBar)
      {
        // Make extra space for outer bars
        return m_rangeX.max + (m_deltaX / 2);
      }
      else
      {
        return m_rangeX.max;
      }
    }

    /** Returns the actual maximum Y data (loaded in SetData).
     */
    double GetMaxY() override
    {
      return m_rangeY.max;
    }

  private:
    /** Initialize the limits for the first point
     */
    void First_Point(double x, double y);

    /** Compute the min/max values as well as the smallest distant between two neighbor points
     */
    static void Check_Limit(double val, mpRange<double> *range, double *last, double *delta);

  DECLARE_DYNAMIC_CLASS_MATHPLOT(mpFXYVector);
};

/** Abstract base class providing plot and labeling functionality for functions F:Y->X.
 Override mpProfile::GetX to implement a function.
 This class is similar to mpFY, but the Plot method is different. The plot is in fact represented by lines
 instead of points, which gives best rendering of rapidly-varying functions, and in general,
 data which are not so close one to another.
 Optionally implement a constructor and pass a name (label) and a label alignment
 to the constructor mpProfile::mpProfile. If the layer name is empty, no label will be plotted.
 */
class WXDLLIMPEXP_MATHPLOT mpProfile: public mpFunction
{
  public:
    /** @param name  Label
     @param flags Label alignment, pass one of #mpALIGN_BOTTOM, #mpALIGN_CENTERX, #mpALIGN_CENTERY, #mpALIGN_TOP.
     */
    mpProfile(const wxString &name = wxEmptyString, int flags = mpALIGN_TOP);

    /** Get function value for argument.
     Override this function in your implementation.
     @param x Argument
     @return Function value
     */
    virtual double GetY(double x) = 0;

  protected:

    /** Layer plot handler.
     This implementation will plot the function in the visible area and
     put a label according to the aligment specified.
     */
    void DoPlot(wxDC &dc, mpWindow &w) override;

  private:
    DECLARE_DYNAMIC_CLASS_MATHPLOT(mpProfile);
};

/**
 * Create a generic FX function
 * Override the ComputeY() function with your function
 */
class mpFXGeneric: public mpFX
{
  public:
    /** @param name  Label of the function
     @param flags Label alignment, pass one of #mpALIGN_RIGHT, #mpALIGN_CENTERY, #mpALIGN_LEFT.
     @param yAxisID ID of the y axis (default 0, the first y axis)
     */
    mpFXGeneric(const wxString &name = wxT("Generic FX function"), const int flags = mpALIGN_LEFT, const unsigned int yAxisID = 0) :
        mpFX(name, flags, yAxisID)
    {
      const wxPen FXpen(*wxBLUE, 1, wxPENSTYLE_SOLID);
      SetDrawOutsideMargins(false);
      SetContinuity(true);
      SetPen(FXpen);
      SetStep(8); // Draw one point over eight
    }

    /** Get function value for argument.
     @param x Argument
     @return Function value
     */
    double GetY(const double x) override
    {
      double y;
      try
      {
        y = ComputeY(x);
      }
      catch (...)
      {
        y = 0;
      }
      m_rangeY.Update(y);
      return y;
    }

    /**
     * Get min Y of the function
     * @return min Y
     */
    double GetMinY() override
    {
      return m_rangeY.min;
    }

    /**
     * Get max Y of the function
     * @return max Y
     */
    double GetMaxY() override
    {
      return m_rangeY.max;
    }

  protected:
    mpRange<double> m_rangeY; //!< Y range

    /**
     * The main computation of the FX function. Override with your function
     * @param x x-coordinate
     * @return the y-coordinate: y = your_function(x)
     */
    virtual double ComputeY(double x) = 0;

  private:
    DECLARE_DYNAMIC_CLASS_MATHPLOT(mpFXGeneric);
};

/**
 * Classic Gaussian distribution
 * f(x) = exp(-(x-μ)²/2σ²)/sqrt(2πσ²)
 */
class mpGaussian: public mpFXGeneric
{
  public:
    /**
     * Classic Gaussian distribution
     * @param mu the mean of the distribution
     * @param sigma the standard deviation of the distribution
     */
    mpGaussian(const double mu, const double sigma) :
      mpFXGeneric(wxT("Gaussian"), mpALIGN_LEFT)
    {
      m_mu = mu;
      m_sigma = sigma;
      m_variance = sigma * sigma;
      m_const = 1.0 / sqrt(2.0 * M_PI * m_variance);
    }

  protected:
    double m_mu;        //!< Mean value
    double m_sigma;     //!< Sigma value
    double m_variance;  //!< Sigma² is the variance
    double m_const;     //!< Const factor

    double ComputeY(const double x) override
    {
      return m_const * exp(-(x - m_mu) * (x - m_mu) / (2.0 * m_variance));
    }

  private:
    DECLARE_DYNAMIC_CLASS_MATHPLOT(mpGaussian);
};

/**
 * Classic Normal distribution
 * f(x) = exp(-(ln(x)-μ)²/2σ²)/(xσ.sqrt(2π))
 */
class mpNormal: public mpFXGeneric
{
  public:
    /**
     * Classic Normal distribution
     * @param mu the mean of the distribution
     * @param sigma the standard deviation of the distribution
     */
    mpNormal(const double mu, const double sigma) :
      mpFXGeneric(wxT("Normal"), mpALIGN_LEFT)
    {
      m_mu = mu;
      m_sigma = sigma;
      m_variance = sigma * sigma;
      m_const = 1.0 / (m_variance * sqrt(2.0 * M_PI));
    }

  protected:
    double m_mu;        //!< Mean value
    double m_sigma;     //!< Sigma value
    double m_variance;  //!< Sigma² is the variance
    double m_const;     //!< Const factor

    double ComputeY(const double x) override
    {
      if (x < 0)
        return 0.0;
      else
      {
        const double tmp = log(x) - m_mu;
        return m_const * exp(-tmp * tmp / (2.0 * m_variance)) / x;
      }
    }

  private:
    DECLARE_DYNAMIC_CLASS_MATHPLOT(mpNormal);
};

//-----------------------------------------------------------------------------
// mpChart
//-----------------------------------------------------------------------------
/** \brief abstract Layer for chart (bar and pie).
 */
class WXDLLIMPEXP_MATHPLOT mpChart: public mpFunction
{
  public:
    /** Default constructor */
		explicit mpChart(const wxString &name = wxEmptyString);

    /** Destructor
     * Note: Default destructor relies on RAII: std::vector destructors automatically release all allocated memory.
     * So, no need to call Clear()
     */
    ~mpChart() override = default;

    /** Set bar values.
     @param data Vector of double. */
    void SetChartValues(const std::vector<double> &data);

    /** Set bar label values.
     @param labelArray Vector of strings containing labels. */
    void SetChartLabels(const std::vector<std::string> &labelArray);

    /** Add data and label
     @param data
     @param label
     */
    void AddData(const double &data, const std::string &label);

    /** Clears all the data, leaving the layer empty.
     * @sa SetBarValues, SetBarLabels
     */
    virtual void Clear();

    bool HasBBox() override
    {
      return (values.size() > 0);
    }

  protected:
    std::vector<double> values;       //!< Values of the chart
    std::vector<std::string> labels;  //!< Labels of the Values

    double m_max_value;               //!< Max value of the values vector
    double m_total_value;             //!< Total of the values vector

  private:
    DECLARE_DYNAMIC_CLASS_MATHPLOT(mpChart);
};

//-----------------------------------------------------------------------------
// mpBarChart  - provided by Jose Davide Rondini
//-----------------------------------------------------------------------------
/* Defines for bar charts label positioning. */
#define mpBAR_NONE      0       //!< No bar labels
#define mpBAR_AXIS_H    1       //!< Labels under X axis - horizontal layout
#define mpBAR_AXIS_V    2       //!< Labels under X axis - vertical layout
#define mpBAR_INSIDE    3       //!< Labels inside bar rectangle
#define mpBAR_TOP       4       //!< Labels over the bar

/** \brief Layer for bar chart.
 */
class WXDLLIMPEXP_MATHPLOT mpBarChart: public mpChart
{
  public:
    /** Debault constructor */
		explicit mpBarChart(const wxString &name = wxEmptyString, double width = 0.5);

    /** Destructor
     * Note: Default destructor relies on RAII: std::vector destructors automatically release all allocated memory.
     * So, no need to call Clear()
     */
    ~mpBarChart() override = default;

    /// Set the colour used to fill the bars.
    void SetBarColour(const wxColour &colour);

    /// Set the bar width in plot units.
    void SetColumnWidth(const double colWidth)
    {
      m_width = colWidth;
    }

    /** Set bar labels positioning. */
    void SetBarLabelPosition(int position);

    /** Get inclusive left border of bounding box.
     @return Value
     */
    double GetMinX() override;

    /** Get inclusive right border of bounding box.
     @return Value
     */
    double GetMaxX() override;

    /** Get inclusive bottom border of bounding box.
     @return Value
     */
    double GetMinY() override;

    /** Get inclusive top border of bounding box.
     @return Value
     */
    double GetMaxY() override;

  protected:

    double m_width;        //!< Width of each bar/column in plot units.
    wxColour m_barColour;  //!< Fill colour used for the bars.
    int m_labelPos;        //!< Bar-label placement mode.
    double m_labelAngle;   //!< Rotation angle used for bar labels, in degrees.

    /** Layer plot handler.
     This implementation will plot the a rectangle for each point from
     x axis and y value.
     */
    void DoPlot(wxDC &dc, mpWindow &w) override;

  private:
    DECLARE_DYNAMIC_CLASS_MATHPLOT(mpBarChart);
};

/** \brief Layer for pie chart.
 * Create a very basic Pie Chart.
 */
class WXDLLIMPEXP_MATHPLOT mpPieChart: public mpChart
{
  public:
    /** Default constructor
     * @param name Label of the pie chart
     * @param radius the radius of the pie chart*/
		explicit mpPieChart(const wxString &name = wxEmptyString, double radius = 20);

    /** Destructor
     * Note: Default destructor relies on RAII: std::vector destructors automatically release all allocated memory.
     * So, no need to call Clear()
     */
    ~mpPieChart() override = default;

    /** Set the center of the pie chart
     * @param center the center of the pie chart
     */
    void SetCenter(const wxPoint center)
    {
      m_center = center;
    }

    /** Get the center of the pie chart
     * @return the center of the pie chart
     */
    wxPoint GetCenter(void) const
    {
      return m_center;
    }

    /** Set colours for the pie.
     @param colourArray Vector of wxColour.
     If colours is not provided then colours is created by the program. */
    void SetPieColours(const std::vector<wxColour> &colourArray);

    /** Get inclusive left border of bounding box.
     @return Value
     */
    double GetMinX() override
    {
      return m_center.x - m_radius;
    }

    /** Get inclusive right border of bounding box.
     @return Value
     */
    double GetMaxX() override
    {
      return m_center.x + m_radius;
    }

    /** Get inclusive bottom border of bounding box.
     @return Value
     */
    double GetMinY() override
    {
      return m_center.y - m_radius;
    }

    /** Get inclusive top border of bounding box.
     @return Value
     */
    double GetMaxY() override
    {
      return m_center.y + m_radius;
    }

  protected:

    double m_radius;                //!< Radius of the pie chart in pixels.
    wxPoint m_center;               //!< Center of the pie chart in device coordinates.
    std::vector<wxColour> colours;  //!< Per-slice colours used when drawing the chart.

    /** Layer plot handler.
     This implementation will plot the a rectangle for each point from
     x axis and y value.
     */
    void DoPlot(wxDC &dc, mpWindow &w) override;

    /// Get the colour used for the slice with the given index.
    const wxColour& GetColour(unsigned int id);

  private:
    DECLARE_DYNAMIC_CLASS_MATHPLOT(mpBarChart);
};

/** @} */

//-----------------------------------------------------------------------------
// mpLayer implementations - furniture (scales, ...)
//-----------------------------------------------------------------------------
/** @name mpLayer implementations - furniture (scales, ...)
 * @{
 */

/** Plot layer implementing an abstract scale ruler.
 The scale numbering automatically adjusts to view and zoom factor.
 */
class WXDLLIMPEXP_MATHPLOT mpScale: public mpLayer
{
  public:
    /** Group of properties, derived from the axis step size and range, that
     control how scale labels are formatted.
     Compute with mpScale::ComputeScaleConstraints() and pass to
     mpScale::FormatLabelValue() / mpScale::GetLabelWidth().
     */
    struct mpScaleConstraints
    {
      double step = 0.0;          //!< Step size between axis ticks
      double maxAxisValue = 0.0;  //!< Maximum absolute value visible on the axis
      bool UseScientific = false; //!< Whether to use scientific notation
      int SignificantDigits = 0;  //!< Significant digits for scientific notation
      int DecimalDigits = 0;      //!< Decimal digits for fixed notation
      double EpsilonScale = 0.0;  //!< Values with a smaller magnitude are shown as "0"
    };

    /** Full constructor.
     @param name Label to plot by the ruler
     @param flags Set the position of the scale with respect to the window.
     @param grids Show grid or not. Give false (default) for not drawing the grid.
     @param labelType optional type of the label (default mpLabel_AUTO) @sa mpLabelType
     @param axisID optional ID of the axis (not use for x-axis)
     */
    mpScale(const wxString &name, int flags, bool grids, mpLabelType labelType = mpLabel_AUTO, mpOptional_uint axisID = std::nullopt);

    /** Check whether this layer has a bounding box.
     This implementation returns \a FALSE thus making the ruler invisible
     to the plot layer bounding box calculation by mpWindow. */
    bool HasBBox() override
    {
      return false;
    }

    /**
     * Return the ID of the Axis. Return int because m_axisID should be equal to -1 if not defined
     */
    int GetAxisID(void) const
    {
      return m_axisID;
    }

    /**
     * Set an ID to the axis.
     * This method should be not used since ID is initialised when we add the axis to the window
     */
    void SetAxisID(const unsigned int yAxisID)
    {
      m_axisID = yAxisID;
    }

    /** Set axis ticks
     @param ticks TRUE to plot axis ticks. */
    void ShowTicks(const bool ticks)
    {
      m_ticks = ticks;
    }

    /** Get axis ticks
     @return true if ticks are shown */
    bool GetShowTicks() const
    {
      return m_ticks;
    }

    /** Set axis grids
     @param grids TRUE to plot axis grids. */
    void ShowGrids(const bool grids)
    {
      m_grids = grids;
    }

    /** Get axis grids
     @return true if grids are shown */
    bool GetShowGrids() const
    {
      return m_grids;
    }

    /** Set axis Label format (used for mpLabel_AUTO draw mode).
     @param format The format string
     @param updateLabelMode Set label mode to mpLabel_USER (we may want to set a format string
            but not change the current label mode */
    void SetLabelFormat(const wxString &format, const bool updateLabelMode = false)
    {
      m_labelFormat = format;
      if (updateLabelMode)
        m_labelType = mpLabel_USER;
    }

    /** Get axis label view mode.
     @return mpLabel_AUTO for normal labels, mpLabel_TIME for time axis in hours, minutes, seconds. */
    mpLabelType GetLabelMode() const
    {
      return m_labelType;
    }

    /** Set axis label view mode.
     @param mode mpLabel_AUTO for normal labels, mpLabel_TIME for time axis in hours, minutes, seconds.
     @param time_conv set time format Local or UTC */
    void SetLabelMode(const mpLabelType mode, const unsigned int time_conv = MP_X_RAWTIME)
    {
      m_labelType = mode;
      m_timeConv = time_conv;
    }

    /** Get axis Label format (used for mpLabel_AUTO draw mode).
     @return The format string */
    const wxString& GetLabelFormat() const
    {
      return m_labelFormat;
    }

    /** Set grid pen
     @param pen Pen, will be copied to internal class member
     */
    void SetGridPen(const wxPen &pen)
    {
      m_gridpen = pen;
    }

    /** Get pen set for this axis.
     @return Pen
     */
    const wxPen& GetGridPen() const
    {
      return m_gridpen;
    }

    /** Enable/Disable automatic scaling for this axis
     @param automaticScalingIsEnabled
     */
    void SetAuto(const bool automaticScalingIsEnabled)
    {
      m_auto = automaticScalingIsEnabled;
    }

    /** Is automatic scaling enabled for this axis?
     @return automaticScalingIsEnabled
     */
    bool GetAuto() const
    {
      return m_auto;
    }

    /** Set the minimum of the scale range when we are in automatic mode
     * @param min minimum of the scale range
     */
    void SetMinScale(const double min)
    {
      m_axisRange.SetMin(min);
    }

    /** Get the minimum of the scale range when we are in automatic mode
     * @return minimum of the scale range
     */
    double GetMinScale() const
    {
      return m_axisRange.min;
    }

    /** Set the maximum of the scale range when we are in automatic mode
     * @param max maximum of the scale range
     */
    void SetMaxScale(const double max)
    {
      m_axisRange.SetMax(max);
    }

    /** Get the maximum of the scale range when we are in automatic mode
     * @return maximum of the scale range
     */
    double GetMaxScale() const
    {
      return m_axisRange.max;
    }

    /** Set the minimum and maximum of the scale range when we are in automatic mode
     * @param min minimum of the scale range
     * @param max maximum of the scale range
     */
    void SetScale(const double min, const double max)
    {
      m_axisRange.Set(min, max);
    }

    /** Get the minimum and maximum of the scale range when we are in automatic mode
     * @param min return the minimum of the scale range
     * @param max return the maximum of the scale range
     */
    void GetScale(double *min, double *max) const
    {
      *min = m_axisRange.min;
      *max = m_axisRange.max;
    }

    /** Set the minimum and maximum of the scale range when we are in automatic mode
     * @param range scale range
     */
    void SetScale(const mpRange<double> range)
    {
      m_axisRange = range;
    }

    /** Get the minimum and maximum of the scale range when we are in automatic mode
     * @return scale range
     */
    mpRange<double> GetScale() const
    {
      return mpRange<double>(m_axisRange);
    }

    /** Set if axis shall be highlighted when a series is dragged over it
     * @param hover true if shall be highlighted
     */
    void SetHovering(const bool hover)
    {
      m_hover = hover;
    }

    /** Get if we are in Logarithmic mode
     * @return true if we are in Logarithmic mode
     */
    virtual bool IsLogAxis()
    {
      return m_isLog;
    }

    /** Set Logarithmic mode
     * @param log True for Logarithmic mode
     */
    virtual void SetLogAxis(const bool log)
    {
      m_isLog = log;
    }

    /** Set the visibility of the mouse coordinates in the info coordinates despite the visibility of the axis
     * @param alwaysVisible if true, mouse coordinates is always visible in the info coordinates
     */
    void SetCoordIsAlwaysVisible(const bool alwaysVisible)
    {
      m_CoordIsAlwaysVisible = alwaysVisible;
    }

    /** Get the visibility of the mouse coordinates in the info coordinates.
     * @return the visibility of the mouse coordinates
     */
    bool GetCoordIsAlwaysVisible() const
    {
      return m_CoordIsAlwaysVisible;
    }

    /**
     * Compute the scale constraints for the given step size and axis range.
     * @param step Step size between axis ticks
     * @param maxAxisValue Maximum absolute value visible on the axis
     * @return The computed constraints, ready to pass to FormatLabelValue()
     */
    static mpScaleConstraints ComputeScaleConstraints(double step, double maxAxisValue);

    /** Formats a label value to a string
     Use m_ScaleConstraints, so this structure must be up to date
     @param value The value to be formated
     @param constraints Scale constraints describing the label format
     @return Label name
     */
    wxString FormatLabelValue(double value, const mpScaleConstraints &constraints);

  protected:
    static constexpr wxCoord kTickSize = 4;        //!< Length of tick line
    static constexpr wxCoord kYAxisExtraSpace = 6; //!< Extra space for Y-axis to make it look good
    static constexpr wxCoord kYAxisTitleSpace = 2; //!< Extra space for Y-axis title to make it look good
    static constexpr wxCoord kYAxisLabelSpace = 2; //!< Extra space for Y-axis tick labels to make it look good
    static constexpr wxCoord kXAxisTitleSpace = 3; //!< Extra space for X-axis title to make it look good

    int m_axisID;                //!< Unique ID that identify this axis. Default -1 mean that axis is not used.
    wxPen m_gridpen;             //!< Grid's pen. Default Colour = LIGHT_GREY, width = 1, style = wxPENSTYLE_DOT
    bool m_ticks;                //!< Flag to show ticks. Default true
    bool m_grids;                //!< Flag to show grids. Default false
    bool m_auto;                 //!< Flag to autosize grids. Default true
    mpRange<double> m_axisRange; //!< Range axis values when autosize is false
    mpLabelType m_labelType;     //!< Select labels mode: mpLabel_AUTO for normal labels, mpLabel_TIME for time axis in hours, minutes, seconds
    unsigned int m_timeConv;     //!< Selects if time has to be converted to local time or not.
    wxString m_labelFormat;      //!< Format string used to print labels
    bool m_isLog;                //!< Is the axis a log axis ?
    bool m_hover = false;        //!< Indicate if axis is hovered by mouse while dragging a series onto it
    bool m_CoordIsAlwaysVisible; //!< If true, the mouse coordinates is visible in the info coordinates despite the visibility of the axis. Default true

    /// virtual function to compute origin of the axis
    /// @param w Current window
    virtual int GetOrigin(mpWindow &w) = 0;

    /** Calculate a 'nice' label step size for the given dataset and desired pixel spacing. Label step
     * size are considered nice if they are 1, 2, 5 or 10 raised to an appropriate power of 10.
     @param scale The scale of the axis, denoted in [pixels / data value]
     @param minLabelSpacing The minimum wanted label spacing in pixels
     @return The 'nice' step size for the interval
     */
    static double GetStep(double scale, int minLabelSpacing);

    /** Draw the name of the scale<br>
     * This function is virtual and need to be overloaded in child class
     * @param dc Current dc
     * @param w Current window
     * @param origin the origin of the axis
     * @param labelSize the size of the label
     */
    virtual void DrawScaleName(wxDC &dc, mpWindow &w, int origin, int labelSize) = 0;

    /** Formats a value to a string used on a log axis
     @param n The value to be formated
     @return Label name for log axis
     */
    static wxString FormatLogValue(double n);

    /** Get label text width for a given value
     @param value Data value
     @param dc Current dc
     @param constraints Scale constraints describing the label format
     @return Label width
     */
    int GetLabelWidth(double value, wxDC &dc, const mpScaleConstraints &constraints);

    /** Checks if scientific notation shall be used on the labels
     @param maxAxisValue absolute value of the visible axis
     @return True if scientific notation shall be used
     */
    static bool UseScientific(double maxAxisValue);

    /** Get number of significant digits to be used in scientific notation
     @param step Step size of the axis ticks
     @param maxAxisValue Maximum absolute value of the visible axis
     @return Number of significant digits
     */
    static int GetSignificantDigits(double step, double maxAxisValue);

    /** Get number of decimal digits to be used in decimal notation
     @param step Step size of the axis ticks
     @return Number of decimal digits
     */
    static int GetDecimalDigits(double step);

  private:
    DECLARE_DYNAMIC_CLASS_MATHPLOT(mpScale);
};


/** Plot layer implementing a x-scale ruler.
 The ruler is fixed at Y=0 in the coordinate system. A label is plotted at
 the bottom-right hand of the ruler. The scale numbering automatically
 adjusts to view and zoom factor.
 */
class WXDLLIMPEXP_MATHPLOT mpScaleX: public mpScale
{
  public:
    /** Full constructor.
     @param name Label to plot by the ruler
     @param flags Set the position of the scale with respect to the window.
     @param grids Show grid or not. Give false (default) for not drawing the grid.
     @param type mpLabel_AUTO for normal labels, mpLabel_TIME for time axis in hours, minutes, seconds. */
		explicit mpScaleX(const wxString &name = _T("X"), const int flags = mpALIGN_CENTERX, const bool grids = false, const mpLabelType type = mpLabel_AUTO) :
        mpScale(name, flags, grids, type)
    {
      m_subtype = mpsScaleX;
    }

    /// Return true when this X axis is aligned at the top edge or top border.
    bool IsTopAxis() const
    {
      return ((GetAlign() == mpALIGN_BORDER_TOP) || (GetAlign() == mpALIGN_TOP));
    }

    /// Return true when this X axis is aligned at the bottom edge or bottom border.
    bool IsBottomAxis() const
    {
      return ((GetAlign() == mpALIGN_BORDER_BOTTOM) || (GetAlign() == mpALIGN_BOTTOM));
    }

  protected:
    /**
     * The y origin coordinate of the X axis
     * We declare it static so we can access to it in mpScaleY
     */
    static int m_orgy;

    /** Layer plot handler.
     This implementation will plot the ruler adjusted to the visible area. */
    void DoPlot(wxDC &dc, mpWindow &w) override;

    int GetOrigin(mpWindow &w) override;
    void DrawScaleName(wxDC &dc, mpWindow &w, int origin, int labelSize) override;

  private:
    DECLARE_DYNAMIC_CLASS_MATHPLOT(mpScaleX);

    /**
     * mpScaleY need to access to the Y origin coordinate to not overwrite X axis when grid is drawn
     */
    friend mpScaleY;
};

/** Plot layer implementing a y-scale ruler.
 If align is set to mpALIGN_CENTERY, the ruler is fixed at X=0 in the coordinate system.
 If the align is set to mpALIGN_TOP or mpALIGN_BOTTOM, the axis is always drawn respectively at
 top or bottom of the window. A label is plotted at the top-right hand of the ruler.
 The scale numbering automatically adjusts to view and zoom factor.
 */
class WXDLLIMPEXP_MATHPLOT mpScaleY: public mpScale
{
  public:
    /** Full constructor.
     @param name Label to plot by the ruler
     @param flags Set the position of the scale with respect to the window.
     @param grids Show grid or not. Give false (default) for not drawing the grid
     @param yAxisID optional yAxisID (default 0)
     @param labelType optional type of the label (default mpLabel_AUTO) @sa mpLabelType
     */
		explicit mpScaleY(const wxString &name = _T("Y"), const int flags = mpALIGN_CENTERY, const bool grids = false, const mpOptional_uint yAxisID = std::nullopt, const mpLabelType labelType = mpLabel_AUTO) :
        mpScale(name, flags, grids, labelType, yAxisID)
    {
      m_subtype = mpsScaleY;
      m_axisWidth = MP_Y_BORDER_SEPARATION;
      m_xPos = 0;
      m_autoHideAxis = false;
    }

    /** Recalculate the axis width based on the label and name text sizes
    @param w Current window used as canvas */
    void UpdateAxisWidth(mpWindow &w);

    /// Get the reserved width of the Y axis in pixels.
    int GetAxisWidth() const
    {
      return m_axisWidth;
    }

    /** Enable or disable automatic hiding of this axis when no series uses it.
     *  @param autoHide true to automatically hide the axis when no series uses it, false to always show it.
     *  @sa mpWindow::ShouldDrawYAxis */
    void SetAutoHideAxis(const bool autoHide)
    {
      m_autoHideAxis = autoHide;
    }

    /// Return true if this axis is automatically hidden when not used by any series.
    bool GetAutoHideAxis() const
    {
      return m_autoHideAxis;
    }

    /// Return true if this Y axis is aligned to the left side.
    bool IsLeftAxis() const
    {
      return ((GetAlign() == mpALIGN_BORDER_LEFT) || (GetAlign() == mpALIGN_LEFT));
    }

    /// Return true if this Y axis is aligned to the right side.
    bool IsRightAxis() const
    {
      return ((GetAlign() == mpALIGN_BORDER_RIGHT) || (GetAlign() == mpALIGN_RIGHT));
    }

    /// Return true if the given X pixel lies within this Y-axis drawing area.
    bool IsInside(const wxCoord xPixel) const
    {
      if ( (IsLeftAxis() || IsRightAxis()) && (xPixel >= m_xPos) && (xPixel <= (m_xPos + m_axisWidth)) )
      {
        return true;
      }
      return false;
    }

  protected:
    int m_axisWidth;      //!< Reserved width for this Y axis including labels, in pixels.
    int m_xPos;           //!< Leftmost X pixel occupied by this axis (starting point).
    bool m_autoHideAxis;  //!< Hide axis automatically if no series uses it. Default: false

    /** Layer plot handler.
     This implementation will plot the ruler adjusted to the visible area. */
    void DoPlot(wxDC &dc, mpWindow &w) override;

    int GetOrigin(mpWindow &w) override;
    void DrawScaleName(wxDC &dc, mpWindow &w, int origin, int maxLabelWidth) override;

  private:
    DECLARE_DYNAMIC_CLASS_MATHPLOT(mpScaleY);
};

//-----------------------------------------------------------------------------
// mpWindow
//-----------------------------------------------------------------------------

/** @name Constants defining mouse modes for mpWindow
 * @{
 */

/** Mouse panning drags the view. Mouse mode for mpWindow. */
#define mpMOUSEMODE_DRAG    0
/** Mouse panning creates a zoom box. Mouse mode for mpWindow. */
#define mpMOUSEMODE_ZOOMBOX 1

/** @} */
/** Define the type for the list of layers inside mpWindow */
//WX_DECLARE_HASH_MAP( int, mpLayer*, wxIntegerHash, wxIntegerEqual, mpLayerList );
typedef std::deque<mpLayer*> mpLayerList;

/**
 * @brief Represents all the informations needed for plotting a layer in one direction (X or Y)
 * This struct holds:
 * - a pointer to the axis associated if exist
 * - the scale and position
 * - the bound
 * - the desired bound
 * It supports equality comparison using the default `operator==` (axis is excluded in the comparaison).
 */
struct mpAxisData
{
    mpScale* axis = nullptr;  //!< Pointer to the axis layer (X or Y)
    double scale = 1.0;       //!< Scale
    double pos = 0;           //!< Position
    mpRange<double> bound;            //!< Range min and max
    mpRange<double> desired;          //!< Desired range min and max
    mpRange<double> lastDesired;      //!< Last desired ranged, used for check if desired has changed

    // Note: we don't use the default operator since we don't want to compare axis pointers
    /// Compare axis data while ignoring the axis pointer itself.
    bool operator==(const mpAxisData& other) const
    {
      return /*(axis == other.axis) && */ (scale == other.scale) && (pos == other.pos) &&
          (bound == other.bound) && (desired == other.desired);
    }
};

/** Define the type for the list of axis */
typedef std::map<int, mpAxisData> mpAxisList;

/**
 * Define the axis we want to update. Could be:
 * - x axis
 * - y axis
 * - x and y axis
 */
typedef enum {
  uXAxis = 1,
  uYAxis = 2,
  uXYAxis = 3
} mpAxisUpdate;

/**
 * Define an event for when we delete a layer
 * @param Sender the mpWindow
 * @param classname the class name of the object we want to delete
 * @param cancel if true, the deletion is canceled (default false)
 * Use like this :
 *  your_plot->SetOnDeleteLayer([this](void *Sender, const wxString &classname, bool &cancel)
 {  your_event_function(Sender, classname, cancel);});
 */
typedef std::function<void(void *Sender, const wxString &classname, bool &cancel)> mpOnDeleteLayer;

/**
 * Define an event for when we have a mouse click
 * Use like this :
 *  your_plot->SetOnUserMouseAction([this](void *Sender, wxMouseEvent &event, bool &cancel)
 {  your_event_function(Sender, event, cancel);});
 */
typedef std::function<void(void *Sender, wxMouseEvent &event, bool &cancel)> mpOnUserMouseAction;

/**
 * Class for drawing mouse magnetization
 * Draw an horizontal and a vertical line at the mouse position
 */
class mpMagnet
{
  public:
    mpMagnet()
    {
      m_enable = false;
      m_show = false;
    }
    ~mpMagnet()
    {
      ;
    }

    /// Enables the magnet
    void Enable(const bool enable)
    {
      m_enable = enable;
    }

    /// Check if magnet is enabled
    bool IsEnabled() const
    {
      return m_enable;
    }

     /// Update the magnet cross to a new mouse position.
    static void DrawCross(wxDC &dc, mpWindow &w);

    /// Check conditions if magnet shall be shown
    bool ShouldBeShown(const wxRect plotArea, const wxPoint mousePos) const
    {
      return m_enable && plotArea.Contains(mousePos);
    }

    /// Set if magnet shall be shown or hidden
    void Show(const bool show)
    {
      m_show = show;
    }

    /// Get shown status
    bool IsShown() const
    {
      return m_show;
    }

  private:
    bool m_enable;             //!< Indicats if magnet is enabled
    bool m_show;               //!< Indicates if magnet shall be shown in plot
};

/** Canvas for plotting mpLayer implementations.

 This class defines a zoomable and moveable 2D plot canvas. Any number
 of mpLayer implementations (scale rulers, function plots, ...) can be
 attached using mpWindow::AddLayer.

 The canvas window provides a context menu with actions for navigating the view.
 The context menu can be retrieved with mpWindow::GetPopupMenu, e.g. for extending it
 externally.

 Since wxMathPlot version 0.03, the mpWindow incorporates the following features:
 - DoubleBuffering (Default=disabled): Can be set with EnableDoubleBuffer
 - Mouse based pan/zoom (Default=enabled): Can be set with EnableMousePanZoom.

 The mouse commands can be visualized by the user through the popup menu, and are:
 - Mouse Move+CTRL: Pan (Move)
 - Mouse Wheel UP: Zoom in
 - Mouse Wheel DOWN: Zoom out
 - Mouse Wheel+CTRL: Vertical scroll
 - Mouse Wheel+SHIFT: Horizontal scroll
 */
class WXDLLIMPEXP_MATHPLOT mpWindow: public wxWindow
{
  public:
    mpWindow()
    {
      InitParameters();
    }

    /** Construct a plotting window.
     * @param parent Parent wxWidgets window.
     * @param id Window identifier.
     * @param pos Initial window position.
     * @param size Initial window size.
     * @param flags Additional wxWidgets window style flags.
     */
    explicit mpWindow(wxWindow *parent, wxWindowID id = wxID_ANY, const wxPoint &pos = wxDefaultPosition, const wxSize &size = wxDefaultSize,
        long flags = 0);

    ~mpWindow() override;

    /** Get reference to context menu of the plot canvas.
     @return Pointer to menu. The menu can be modified.
     */
    wxMenu* GetPopupMenu()
    {
      return &m_popmenu;
    }

    /** Add a plot layer to the canvas.
     @param layer Pointer to layer. The mpLayer object will get under control of mpWindow,
     i.e. it will be delete'd on mpWindow destruction
     @param fit States whether to fit all functions / series to the plot after adding the layer.
     @param refreshConfig States whether to refresh the config window (if exist)
     @retval TRUE Success
     @retval FALSE Failure. layer = NULL or layer already exist (Coords or Legend).
     */
    bool AddLayer(mpLayer *layer, bool fit = true, bool refreshConfig = true);

    /** Remove a plot layer from the canvas.
     @param layer Pointer to layer. The mpLayer object will be destructed using delete.
     @param alsoDeleteObject If set to mpYesDelete, the mpLayer object will be also "deleted", not just removed from the internal list.
     In case mpForceDelete, the mpLayer object is deleted even if m_CanDelete is false
     @param refreshDisplay States whether to refresh the display (UpdateAll) after removing the layer.
     @param refreshConfig States whether to refresh the config window (if exist)
     @return true if layer is deleted correctly

     N.B. If alsoDeleteObject is false, only the layer pointer in the mpWindow is removed, the layer object still exists.
	   WARNING: Invalidates any extant m_layers iterators!
	   WARNING: If alsoDeleteObject is true, the layer object object is deleted but his reference (pointer) is not set to NULL.
     */
    bool DelLayer(mpLayer *layer, mpDeleteAction alsoDeleteObject, bool refreshDisplay = true, bool refreshConfig = true);

    /** Remove all layers from the plot.
     @param alsoDeleteObject If set to true, the mpLayer objects will be also "deleted", not just removed from the internal list.
     @param refreshDisplay States whether to refresh the display (UpdateAll) after removing the layers.
     See DelLayer() for more infos
     */
    void DelAllLayers(mpDeleteAction alsoDeleteObject, bool refreshDisplay = true);

    /** Remove all plot layers.
     @param alsoDeleteObject If set to true, the mpLayer objects will be also "deleted", not just removed from the internal list.
     @param func Select type of plot
     @param refreshDisplay States whether to refresh the display (UpdateAll) after removing the layers.
     @param refreshConfig States whether to refresh the config window (if exist)
     See DelLayer() for more infos
     */
    void DelAllPlot(mpDeleteAction alsoDeleteObject, mpFunctionType func = mpfAllType, bool refreshDisplay = true, bool refreshConfig = true);

    /** Remove all extra y axis after the selected y axis.
     @param alsoDeleteObject If set to true, the mpLayer objects will be also "deleted", not just removed from the internal list.
     @param yAxisID the ID of the axis to keep (Default 0). Remove all y axis after this ID. If y-axis ID < 0, remove all y axis.
     @param refreshDisplay States whether to refresh the display (UpdateAll) after removing the layers.
     See DelLayer() for more infos
     */
    void DelAllYAxisAfterID(mpDeleteAction alsoDeleteObject, int yAxisID = 0, bool refreshDisplay = true);

    /*! Get the layer in list position indicated.
     N.B. You <i>must</i> know the index of the layer inside the list!
     @param position position of the layer in the layers list
     @return pointer to mpLayer
     */
    mpLayer* GetLayer(int position);

    /*! Get the position of the layer in the list.
     @param layer the layer to find
     @return the position of the layer or -1 if not found
     */
    int GetLayerPosition(const mpLayer* layer);

    /*! Get the layer of a certain type in list position indicated.
     N.B. You <i>must</i> know the index of the layer inside the list!
     @param position position of the layer in the layers list
     @param type of the layer
     @return pointer to mpLayer
     */
    mpLayer* GetLayersType(int position, mpLayerType type);

    /*! Get the layer plot in list position indicated.
     N.B. You <i>must</i> know the index of the layer plot inside the list of plot!
     @param position position of the layer plot in the layers plot list
     @param func type of the function we want to get (default mpfAllType)
     @return pointer to mpLayer
     */
    mpLayer* GetLayerPlot(int position, mpFunctionType func = mpfAllType);

    /*! Get the layer axis in list position indicated.
     N.B. You <i>must</i> know the index of the layer axis inside the list of axis!
     @param position position of the layer axis in the layers axis list
     @param scale type of the axis we want to get (default mpsAllType)
     */
    mpScale* GetLayerAxis(int position, mpScaleType scale = mpsAllType);

    /*!
     * Return the serie n
     * If the serie not exist then create it
     * @param n the number of the series
     * @param name the name to give to the series in case we create it.
     * @param create if true and the series doesn't exist, then we'll create it.
     * @return the existing or created series. NULL if not found or not created.
     */
    mpFXYVector* GetXYSeries(unsigned int n, const wxString &name = _T("Serie "), bool create = true);

    /*!
     * Search the point of the layer plot nearest a point
     * @param ix x-coordinate
     * @param iy y-coordinate
     * @return An mpPlotHit (colour + data-space coordinates) of the closest
     *         plot point, or std::nullopt if no plot is near the point.
     */
    std::optional<mpPlotHit> GetClosestPlot(wxCoord ix, wxCoord iy);

    /*! Get the layer by its name (case sensitive).
     @param name The name of the layer to retrieve
     @return A pointer to the mpLayer object, or NULL if not found.
     */
    mpLayer* GetLayerByName(const wxString &name);

    /*! Get the first layer by its class name (case sensitive).
     @param name The class name of the layer to retrieve
     @return A pointer to the mpLayer object, or NULL if not found.
     */
    mpLayer* GetLayerByClassName(const wxString &name);

    /*!
     * Flag for refresh legend
     */
    void RefreshLegend(void);

    /*! Check if a specific Y-axis is used by at least one function
     @param yAxisID ID of Y axis to check
     @param position get the position in the list of function if found
     @return True if specified Y-axis is used, false otherwise
     */
    bool IsYAxisUsedByFunction(int yAxisID);

    /*! Check if a Y-axis should be drawn and take up space in the margins.
     The axis must be visible and, if its auto hide option is set, used by at least one function.
     @param yAxis Y axis to check
     @return True if the axis should be drawn, false otherwise
     */
    bool ShouldDrawYAxis(const mpScaleY &yAxis);


    /*! Get the first scale X layer (X axis).
     @return A pointer to the mpScaleX object, or NULL if not found.
     */
    mpScaleX* GetLayerXAxis() const;

    /*! Get the scale Y layer (Y axis) with a specific yAxisID
     @return A pointer to the mpScaleY object, or NULL if not found.
     */
    mpScaleY* GetLayerYAxis(int yAxisID);

    /** Set current view's X scale and refresh display.
     @param scaleX New scale, must not be 0.
     */
    void SetScaleX(const double scaleX)
    {
      if (MP_ISNOTNULL(scaleX))
      {
        m_AxisDataX.scale = scaleX;
        UpdateDesiredBoundingBox(uXAxis);
      }
      UpdateAll();
    }

    /** Get current view's X scale.
     See @ref mpLayer::Plot "rules for coordinate transformation"
     @return Scale
     */
    double GetScaleX(void) const
    {
      return m_AxisDataX.scale;
    }

    /** Set current view's Y scale and refresh display.
     @param scaleY New scale, must not be 0.
     @param yAxisID Y axis ID to set scale
     */
    void SetScaleY(const double scaleY, const int yAxisID)
    {
      assert(m_AxisDataYList.count(yAxisID) != 0);
      if (MP_ISNOTNULL(scaleY))
      {
        m_AxisDataYList[yAxisID].scale = scaleY;
        UpdateDesiredBoundingBox(uYAxis);
      }
      UpdateAll();
    }

    /** Get current view's Y scale.
     See @ref mpLayer::Plot "rules for coordinate transformation"
     @param yAxisID Y axis ID to get scale
     @return Scale
     */
    double GetScaleY(const int yAxisID)
    {
      assert(m_AxisDataYList.count(yAxisID) != 0);
      return m_AxisDataYList[yAxisID].scale;
    } // Schaling's method: maybe another method exists with the same name

    [[deprecated("Incomplete, use UpdateBBox instead")]]
    /** Update bound for mpFX and mpFY when axis is scaled.
     * \deprecated Incomplete! Use UpdateBBox! */
    void SetBound();

    /** Get bounding box for X axis. */
    mpRange<double> GetBoundX(void) const
    {
      return m_AxisDataX.bound;
    }

    /** Get desired bounding box for X axis. */
    mpRange<double> GetDesiredBoundX(void) const
    {
      return m_AxisDataX.desired;
    }

    /** Get bounding box for Y axis of ID yAxisID.
     @param yAxisID Y axis ID to get bound
     */
    mpRange<double> GetBoundY(const int yAxisID)
    {
      assert(m_AxisDataYList.count(yAxisID) != 0);
      return m_AxisDataYList[yAxisID].bound;
    }

    /** Get desired bounding box for Y axis of ID yAxisID.
     @param yAxisID Y axis ID to get bound
     */
    mpRange<double> GetDesiredBoundY(const int yAxisID)
    {
      assert(m_AxisDataYList.count(yAxisID) != 0);
      return m_AxisDataYList[yAxisID].desired;
    }

    /** Get the visible range for X axis, i.e. the range of X values currently visible in the plot area.
     * @return The active range for X axis.
     */
    mpRange<double> GetVisibleRangeX()
    {
      return mpRange<double>(m_AxisDataX.pos + (m_margin.left / m_AxisDataX.scale), m_AxisDataX.pos + ((m_margin.left + GetPlotWidth()) / m_AxisDataX.scale));
    }

    /** Get the visible range for Y axis of ID yAxisID, i.e. the range of Y values currently visible in the plot area.
     * @param yAxisID Y axis ID to get active range
     * @return The active range for Y axis.
     */
    mpRange<double> GetVisibleRangeY(const unsigned int yAxisID = 0)
    {
      assert(m_AxisDataYList.count(yAxisID) != 0);
      const mpAxisData& yData = m_AxisDataYList[yAxisID];
      return mpRange<double>(yData.pos - ((m_margin.top + GetPlotHeight()) / yData.scale), yData.pos - (m_margin.top / yData.scale));
    }

    /**
     * Returns the bounds for all Y-axes.
     * @return A map from Y-axis ID to its bound.
     */
    std::unordered_map<int, mpRange<double>> GetAllBoundY()
    {
      std::unordered_map<int, mpRange<double>> yRange;
      for (const auto& [m_yID, m_yData] : m_AxisDataYList)
      {
        yRange[m_yID] = m_yData.bound;
      }
      return yRange;
    }

    /**
     * Returns the desired bounds for all Y-axes.
     * @return A map from Y-axis ID to its desired bound.
     */
    std::unordered_map<int, mpRange<double>> GetAllDesiredY()
    {
      std::unordered_map<int, mpRange<double>> yRange;
      for (const auto& [m_yID, m_yData] : m_AxisDataYList)
      {
        yRange[m_yID] = m_yData.desired;
      }
      return yRange;
    }

    /** Set current view's X position and refresh display.
     @param posX New position that corresponds to the center point of the view.
     */
    void SetPosX(const double posX)
    {
      m_AxisDataX.pos = posX;
      UpdateDesiredBoundingBox(uXAxis);
      UpdateAll();
    }

    /** Get current view's X position.
     See @ref mpLayer::Plot "rules for coordinate transformation"
     @return X Position in layer coordinate system, that corresponds to the center point of the view.
     */
    double GetPosX(void) const
    {
      return m_AxisDataX.pos;
    }

    /** Set current view's Y position and refresh display.
     @param posYList New position that corresponds to the center point of the view.
     IMPORTANT: posYList items must be in the same order of Y axis list
     */
    void SetPosY(std::unordered_map<int, double>& posYList)
    {
      for (auto& [m_yID, m_yData] : m_AxisDataYList)
      {
        m_yData.pos = posYList[m_yID];
      }
      UpdateDesiredBoundingBox(uYAxis);
      UpdateAll();
    }

    /** Get current view's Y position.
     See @ref mpLayer::Plot "rules for coordinate transformation"
     @param yAxisID Y axis ID to get Pos
     @return Y Position in layer coordinate system, that corresponds to the center point of the view.
     */
    double GetPosY(const int yAxisID)
    {
      assert(m_AxisDataYList.count(yAxisID) != 0);
      return m_AxisDataYList[yAxisID].pos;
    }

    /** Get the number of Y axis.
     @return The number of Y axis in m_AxisDataYList
     */
    int GetNOfYAxis(void) const
    {
      return (int)m_AxisDataYList.size();
    }

    /** Get the Y-axis data map
     @return The Y-axis data map
     */
    const mpAxisList& GetAxisDataYList(void) const
    {
      return m_AxisDataYList;
    }

    /** Set current view's dimensions in device context units.
     Needed by plotting functions. It doesn't refresh display.
     @param scrX New position that corresponds to the center point of the view.
     @param scrY New position that corresponds to the center point of the view.
     */
    void SetScreen(const int scrX, const int scrY)
    {
      m_scrX = scrX;
      m_scrY = scrY;
      UpdatePlotBoundaries();
    }

    /** Get current view's X dimension in device context units.
     Usually this is equal to wxDC::GetSize, but it might differ thus mpLayer
     implementations should rely on the value returned by the function.
     See @ref mpLayer::Plot "rules for coordinate transformation"
     @return X dimension.
     */
    int GetScreenX(void) const
    {
      return m_scrX;
    }

    /** Get current view's Y dimension in device context units.
     Usually this is equal to wxDC::GetSize, but it might differ thus mpLayer
     implementations should rely on the value returned by the function.
     See @ref mpLayer::Plot "rules for coordinate transformation"
     @return Y dimension.
     */
    int GetScreenY(void) const
    {
      return m_scrY;
    }

    /** Set current view's X and Y position and refresh display.
     @param posX New position that corresponds to the center point of the view.
     @param posYList New positions that corresponds to the center point of the view.
     IMPORTANT: posYList items must be in the same order of Y axis list
     */
    void SetPos(const double posX, std::unordered_map<int, double>& posYList)
    {
      m_AxisDataX.pos = posX;
      SetPosY(posYList);
    }

    /** Converts mpWindow (screen) pixel coordinates into graph (floating point) coordinates,
     * using current mpWindow position and scale.
     * @sa p2y,x2p,y2p */
    double p2x(const wxCoord pixelCoordX) const
    {
      return m_AxisDataX.pos + (pixelCoordX / m_AxisDataX.scale);
    }

    /** Converts mpWindow (screen) pixel coordinates into graph (floating point) coordinates,
     * using current mpWindow position and scale.
     * @sa p2x,x2p,y2p */
    double p2y(const wxCoord pixelCoordY, const int yAxisID = 0)
    {
      assert(m_AxisDataYList.count(yAxisID) != 0);
      if (m_AxisDataYList.count(yAxisID) == 0)
        return 0.0;
      return m_AxisDataYList[yAxisID].pos - (pixelCoordY / m_AxisDataYList[yAxisID].scale);
    }

    /** Converts graph (floating point) coordinates into mpWindow (screen) pixel coordinates,
     * using current mpWindow position and scale.
     * @sa p2x,p2y,y2p */
    wxCoord x2p(const double x) const
    {
      return (wxCoord)((x - m_AxisDataX.pos) * m_AxisDataX.scale);
    }

    /** Converts graph (floating point) coordinates into mpWindow (screen) pixel coordinates,
     * using current mpWindow position and scale.
     * @sa p2x,p2y,x2p */
    wxCoord y2p(const double y, const int yAxisID = 0)
    {
      assert(m_AxisDataYList.count(yAxisID) != 0);
      if (m_AxisDataYList.count(yAxisID) == 0)
        return 0;
      return (wxCoord)((m_AxisDataYList[yAxisID].pos - y) * m_AxisDataYList[yAxisID].scale);
    }

    /** Deprecated: Enable/disable the double-buffering of the window, eliminating the flicker (default=enabled). */
    [[deprecated("Deprecated - use EnableBufferedPaintDC??")]]
    void EnableDoubleBuffer(const bool enabled)
    {
      EnableBufferedPaintDC(enabled);
    }

    /** Enable/disable the auto buffering of PaintDC. Used to further elimitate flickering of overlays (see RenderOverlays())
     * @param enabled Enable/disable auto buffering
     */
    void EnableBufferedPaintDC(const bool enabled)
    {
      m_enableBufferedPaintDC = enabled;
    }

    /** Enable/disable the feature of pan/zoom with the mouse (default=enabled)
     */
    void EnableMousePanZoom(const bool enabled)
    {
      m_enableMouseNavigation = enabled;
    }

    /** Enable or disable X/Y scale aspect locking for the view.
     @note Explicit calls to mpWindow::SetScaleX and mpWindow::SetScaleY will set
     an unlocked aspect, but any other action changing the view scale will
     lock the aspect again.
     */
    void LockAspect(bool enable = true);

    /** Checks whether the X/Y scale aspect is locked.
     @retval TRUE Locked
     @retval FALSE Unlocked
     */
    bool IsAspectLocked() const
    {
      return m_lockaspect;
    }

    /** Set view to fit global bounding box of all plot layers and refresh display with UpdateAll().
     Scale and position will be set to show all attached mpLayers.
     The X/Y scale aspect lock is taken into account.
     */
    void Fit() override;

    /** Set view to fit a given bounding box and refresh display with UpdateAll().
     The X/Y scale aspect lock is taken into account.
     If provided, the parameters printSizeX and printSizeY are taken as the DC size, and the
     pixel scales are computed accordingly. Also, in this case the passed borders are not saved
     as the "desired borders", since this use will be invoked only when printing.
     */
    void Fit(const mpRange<double> &rangeX, std::unordered_map<int, mpRange<double>> rangeY, bool updateDesired = true, wxCoord *printSizeX = nullptr, wxCoord *printSizeY = nullptr);

    /** Similar to Fit() but only fit in X. Intentionally don't call UpdateAll() since
     *  you might want to perform other actions before updating plot
     */
    void FitX(void);

    /** Similar to Fit() but only fit in Y and only one Y-axis, specified by ID. Intentionally
     *  don't call UpdateAll() since you might want to perform other actions before updating plot
     * @param yAxisID indicating which Y-axis to fit
     */
    void FitY(int yAxisID);

    /** Zoom into current view and refresh display
     * @param centerPoint The point (pixel coordinates) that will stay in the same position on the screen after
     * the zoom (by default, the center of the mpWindow).
     */
    void ZoomIn(const wxPoint &centerPoint = wxDefaultPosition);

    /** Zoom out current view and refresh display
     * @param centerPoint The point (pixel coordinates) that will stay in the same position on the screen after
     * the zoom (by default, the center of the mpWindow).
     */
    void ZoomOut(const wxPoint &centerPoint = wxDefaultPosition);

    /** Zoom in current view along X around center and refresh display */
    void ZoomInX();

    /** Zoom out current view along X around center and refresh display */
    void ZoomOutX();

    /** Zoom in current view along Y around center and refresh display
    @param yAxisID Optional Y-axis ID used to specify which Y-axis to zoom */
    void ZoomInY(mpOptional_int yAxisID = std::nullopt);

    /** Zoom out current view along Y around center and refresh display
    @param yAxisID Optional Y-axis ID used to specify which Y-axis to zoom */
    void ZoomOutY(mpOptional_int yAxisID = std::nullopt);

    /** Zoom view fitting given coordinates to the window (p0 and p1 do not need to be in any specific order)
     * @param p0 initial point
     * @param p1 final point
     */
    void ZoomRect(wxPoint p0, wxPoint p1);

    /** Refresh display */
    void UpdateAll();

    // Added methods by Davide Rondini

    /** Counts the number of plot layers, including axes: this is to count only the layers which have a bounding box.
     \return The number of profiles plotted.
     */
    unsigned int CountLayers();

    /** Counts the number of plot layers, whether or not they have a bounding box.
     \return The number of layers in the mpWindow. */
    unsigned int CountAllLayers() const
    {
      return (unsigned int)m_layers.size();
    }

    /** Counts the number of plot layers: this is to count only the layers which have a plot.
     \return The number of profiles plotted.
     */
    unsigned int CountLayersType(mpLayerType type);

    /** Counts the number of XY plot layers.
     \return The number of XY plot plotted.
     */
    unsigned int CountLayersFXYPlot();

    /** Update m_desired bounds. Store the min and max position of the visible data
     *  in the plot. Used primarily during frame resizing via OnSize so that the data
     *  stays in the same place when resizing the frame. Needs to be updated whenever
     *  m_posX, m_scaleX, m_posY or m_scaleY is updated.
     *  @param update the axis to be updated
     */
    void UpdateDesiredBoundingBox(const mpAxisUpdate update)
    {
      // Change on X axis
      if ((update & uXAxis) && (GetPlotWidth() > 0))
      {
        m_AxisDataX.desired = GetVisibleRangeX();
      }

      // Change on Y axis
      if ((update & uYAxis) && (GetPlotHeight() > 0))
      {
        for (auto& [yID, yData] : m_AxisDataYList)
        {
          yData.desired = GetVisibleRangeY(yID);
        }
      }
    }

    /**
     * Return a bounding box for an y-axis ID
     * @param desired if true return desired bound else return bound
     * @param yAxisID the y-axis ID (default 0)
     */
    mpFloatRectSimple GetBoundingBox(const bool desired, const unsigned int yAxisID = 0)
    {
      assert(m_AxisDataYList.count(yAxisID) != 0);
      if (desired)
        return mpFloatRectSimple(m_AxisDataX.desired, m_AxisDataYList[yAxisID].desired);
      else
        return mpFloatRectSimple(m_AxisDataX.bound, m_AxisDataYList[yAxisID].bound);
    }

    /** Is the given point inside the current bounding box for the selected Y axis?
     * @param px x-coordinates
     * @param py y-coordinates
     * @param yAxisID the y-axis ID
     */
    bool PointIsInsideBound(const double px, const double py, const int yAxisID)
    {
      if (m_AxisDataYList.count(yAxisID) == 0)
        return false;

      return m_AxisDataX.bound.PointIsInside(px) && GetBoundY(yAxisID).PointIsInside(py);
    }

    /** Ensure the bounding box includes the given point for the selected Y axis.
     * @param px point on x-axis
     * @param py point on y-axis
     * @param yAxisID the y-axis ID
     */
    void UpdateBoundingBoxToInclude(const double px, const double py, const int yAxisID)
    {
      if (m_AxisDataYList.count(yAxisID) == 0)
        return ;

      m_AxisDataX.bound.Update(px);
      m_AxisDataYList[yAxisID].bound.Update(py);
    }

    /* Initialize bounding box with an initial point
     * @param px point on x-axis
     * @param py point on y-axis
     * @param yAxisID the y-axis ID
     */
    /// Initialize the bounding box from a first point for the selected Y axis.
    void InitializeBoundingBox(const double px, const double py, const int yAxisID)
    {
      if (m_AxisDataYList.count(yAxisID) == 0)
        return ;

      m_AxisDataX.bound.Set(px, px);
      m_AxisDataYList[yAxisID].bound.Set(py, py);
    }

    /** Enable/disable scrollbars
     @param status Set to true to show scrollbars */
    void SetMPScrollbars(bool status);

    /** Get scrollbars status.
     @return true if scrollbars are visible */
    bool GetMPScrollbars() const
    {
      return m_enableScrollBars;
    }

    /** Draw the window on a wxBitmap, then save it to a file.
     @param filename File name where to save the screenshot
     @param type image type to be saved: see wxImage output file types for flags
     @param imageSize Set a size for the output image. Default is the same as the screen size
     @param fit Decide whether to fit the plot into the size*/
    bool SaveScreenshot(const wxString &filename, int type = wxBITMAP_TYPE_BMP, wxSize imageSize = wxDefaultSize, bool fit = false);

    /**
     * Get a screen shot of the window plot
     */
    wxBitmap* BitmapScreenshot(wxSize imageSize = wxDefaultSize, bool fit = false);

    /**
     * Send the screen shot to the Clipboard
     */
    void ClipboardScreenshot(wxSize imageSize = wxDefaultSize, bool fit = false);

    /**
     * Set wildcard for LoadFile() function when we use wxFileDialog
     */
    void SetWildcard(const wxString &wildcard)
    {
      m_wildcard = wildcard;
    }

    /**
     * Get wildcard
     */
    const wxString& GetWildcard(void) const
    {
      return m_wildcard;
    }

    /**
     * Load a data file like a csv file
     * Data must be formatted in 2 or more columns. First column is X value and others columns are Y values that represent several series.
     * Each columns are separated by space or ; or tab character.
     * Lines beginning with # are ignored (comment lines)
     * @param filename Complete path name of the file. If empty, call wxFileDialog to select file with m_wildcard to filter files
     */
    bool LoadFile(const wxString &filename = wxEmptyString);

    /**
     * Set the default directory for wxFileDialog
     * @param dirname the name of the directory
     */
    void SetDefaultDir(const wxString &dirname)
    {
      m_DefaultDir = dirname;
    }

    /** This value sets the zoom steps whenever the user clicks "Zoom in/out" or performs zoom with the mouse wheel.
     *  It must be a number above unity. This number is used for zoom in, and its inverse for zoom out. Set to 1.5 by default. */
    static double m_zoomIncrementalFactor;

    /** This value sets the default behaviour when a series is not visible for the legend display.
     *  If true the legend is always visible and striked when the series is not displayed in the plot.
     */
    static bool m_DefaultLegendIsAlwaysVisible;

    /**
     * Set if legend is always visible even if series is not plotted
     * @param visible if true, legend is always visible
     * @sa m_DefaultLegendIsAlwaysVisible
     */
    static void SetDefaultLegendIsAlwaysVisible(const bool visible)
    {
      m_DefaultLegendIsAlwaysVisible = visible;
    }

    /** This value sets the default behaviour when an axis is not visible for the mouse info coordinates display.
     *  If true (default) the mouse coordinates is always displayed.
     */
    static bool m_DefaultCoordIsAlwaysVisible;


    /**
     * Set if plot shall be auto fitted when hiding or showing axis and series via mouse
     * @param autoFit Sets auto fit
     */
    void SetAutoFit(const bool autoFit)
    {
      m_autoFit = autoFit;
    }

    /** Set window margins, creating a blank area where some kinds of layers cannot draw.
     * This is useful for example to draw axes outside the area where the plots are drawn.
     @param top Top border
     @param right Right border
     @param bottom Bottom border
     @param left Left border */
    void SetMargins(int top, int right, int bottom, int left);

    /** Update margins if e.g. more axis have been added. */
    void UpdateMargins();

    /** Update all plot boundaries variables
     */
    void UpdatePlotBoundaries();

    /** Set the top margin. @param top Top Margin */
    void SetMarginTop(const int top)
    {
      SetMargins(top, m_marginOuter.right, m_marginOuter.bottom, m_marginOuter.left);
    }

    /** Get the top margin.
     * @param minusExtra (default false): return top margin minus extra margin
     */
    int GetMarginTop(const bool minusExtra = false) const
    {
      if (minusExtra)
        return m_margin.top - m_extraMargin;
      else
        return m_margin.top;
    }

    /** Set the right margin. @param right Right Margin */
    void SetMarginRight(const int right)
    {
      SetMargins(m_marginOuter.top, right, m_marginOuter.bottom, m_marginOuter.left);
    }

    /** Get the right margin.
     * @param minusExtra (default false): return right margin minus extra margin
     */
    int GetMarginRight(const bool minusExtra = false) const
    {
      if (minusExtra)
        return m_margin.right - m_extraMargin;
      else
        return m_margin.right;
    }

    /** Get the right outer margin, exluding Y-axis. */
    int GetMarginRightOuter() const
    {
      return m_marginOuter.right;
    }

    /** Set the bottom margin. @param bottom Bottom Margin */
    void SetMarginBottom(const int bottom)
    {
      SetMargins(m_marginOuter.top, m_marginOuter.right, bottom, m_marginOuter.left);
    }

    /** Get the bottom margin.
     * @param minusExtra (default false): return bottom margin minus extra margin
     */
    int GetMarginBottom(const bool minusExtra = false) const
    {
      if (minusExtra)
        return m_margin.bottom - m_extraMargin;
      else
        return m_margin.bottom;
    }

    /** Set the left margin. @param left Left Margin */
    void SetMarginLeft(const int left)
    {
      SetMargins(m_marginOuter.top, m_marginOuter.right, m_marginOuter.bottom, left);
    }

    /** Get the left margin
     * @param minusExtra (default false): return left margin minus extra margin
     */
    int GetMarginLeft(const bool minusExtra = false) const
    {
      if (minusExtra)
        return m_margin.left - m_extraMargin;
      else
        return m_margin.left;
    }

    /** Set the extra margin. @param extra Extra Margin */
    void SetExtraMargin(const int extra)
    {
      m_extraMargin = extra;
      UpdateMargins();
    }

    /** Get the extra margin. */
    int GetExtraMargin() const
    {
      return m_extraMargin;
    }

    /** Get the left outer margin, exluding Y-axis. */
    int GetMarginLeftOuter() const
    {
      return m_marginOuter.left;
    }

    /** Get the width of the plot. */
    int GetPlotWidth() const
    {
      return m_plotBoundariesMargin.GetWidth();
    }

    /** Get the height of the plot. */
    int GetPlotHeight() const
    {
      return m_plotBoundariesMargin.GetHeight();
    }

    /** Get the boundaries of the plot.
     * Bond is reduced by m_extraMargin constant
     * @param with_margin: include margin if true
     */
    mpRect GetPlotBoundaries(const bool with_margin) const
    {
      mpRect bond;
      if (with_margin)
      {
        bond = m_plotBoundariesMargin;
      }
      else
      {
        bond.startPx = 0;
        bond.startPy = 0;
        bond.endPx = m_scrX;
        bond.endPy = m_scrY;
      }
      bond.startPx -= m_extraMargin;
      bond.endPx += m_extraMargin;
      bond.startPy -= m_extraMargin;
      bond.endPy += m_extraMargin;
      return bond;
    }

    /** Calculate width of all axes to the left of this axis. If y-axis ID is not specified,
     * calculate width of all left axes
     @param yAxisID of this y-axis  */
    int GetLeftYAxesWidth(mpOptional_int yAxisID = std::nullopt);

    /** Calculate width of all axes to the right of this axis. If y-axis ID is not specified,
     * calculate width of all right axes
     @param yAxisID of this y-axis */
    int GetRightYAxesWidth(mpOptional_int yAxisID = std::nullopt);

    /** Set the draw of the box around the plot. */
    void SetDrawBox(const bool drawbox)
    {
      m_drawBox = drawbox;
    }

    /** Get the draw of the box around the plot. */
    bool GetDrawBox() const
    {
      return m_drawBox;
    }

    /** Check if a given point is inside the area of a visible Y-axis and returns its ID if so.
     @param point The position to be checked
     @return point If the point is inside a Y-Axis, returns its ID, otherwise -1 */
    mpOptional_int IsInsideYAxis(const wxPoint &point);

    /** Check if a given point is inside the area of a mpInfoLayer and eventually returns its pointer.
     @param point The position to be checked
     @return point If an info layer is found, returns its pointer, NULL otherwise */
    mpInfoLayer* IsInsideInfoLayer(const wxPoint &point);

    /** Sets the visibility of a layer by its name.
     @param name The layer name to set visibility
     @param viewable the view status to be set */
    void SetLayerVisible(const wxString &name, bool viewable);

    /** Check whether a layer with given name is visible
     @param name The layer name
     @return layer visibility status */
    bool IsLayerVisible(const wxString &name);

    /** Check whether the layer at given position is visible
     @param position The layer position in layer list
     @return layer visibility status */
    bool IsLayerVisible(const unsigned int position);

    /** Sets the visibility of a layer by its position in layer list.
     @param position The layer position in layer list
     @param viewable the view status to be set */
    void SetLayerVisible(const unsigned int position, bool viewable);

    /** Set Color theme. Provide colours to set a new colour theme.
     @param bgColour Background colour
     @param drawColour The colour used to draw all elements in foreground, axes excluded
     @param axesColour The colour used to draw axes (but not their labels) */
    void SetColourTheme(const wxColour &bgColour, const wxColour &drawColour, const wxColour &axesColour);

    /** Get axes draw colour
     @return reference to axis colour used in theme */
    const wxColour& GetAxesColour() const
    {
      return m_axColour;
    }

    /// Get the plot background colour.
    const wxColour& GetbgColour() const
    {
      return m_bgColour;
    }

    /// Set the plot background colour.
    void SetbgColour(const wxColour &colour)
    {
      m_bgColour = colour;
    }

    /// Set the margin background colour.
    void SetMarginColour(const wxColour &colour)
    {
      m_marginColour = colour;
    }

    /// Get the plot foreground colour.
    const wxColour& GetfgColour() const
    {
      return m_fgColour;
    }

    /// Set the plot foreground colour.
    void SetfgColour(const wxColour &colour)
    {
      m_fgColour = colour;
    }

    /** On delete layer event
     * Allows the user to perform certain actions before deleting the layer.
     * The user can abort the deletion.
     * See mpOnDeleteLayer type.
     */
    void SetOnDeleteLayer(const mpOnDeleteLayer &event)
    {
      m_OnDeleteLayer = event;
    }

    /** Remove the 'delete layer event' callback */
    void UnSetOnDeleteLayer()
    {
      m_OnDeleteLayer = nullptr;
    }

    /** On user mouse action event
     * Allows the user to perform certain actions before normal event processing.
     * The user has the possibility to interrupt or continue the normal processing of the event.
     */
    void SetOnUserMouseAction(const mpOnUserMouseAction &userMouseEventHandler)
    {
      m_OnUserMouseAction = userMouseEventHandler;
    }

    /** Remove the 'user mouse action event' callback */
    void UnSetOnUserMouseAction()
    {
      m_OnUserMouseAction = nullptr;
    }

    /**
     * Is this an X axis to be displayed with log scale?
     * It is really an axis property but as we need to control the bound and the scale,
     * it is easiest and faster to declare this property here
     */
    bool IsLogXaxis() const
    {
      if (m_AxisDataX.axis)
        return static_cast<mpScaleX*>(m_AxisDataX.axis)->IsLogAxis();
      else
        return false;
    }

    /**
     * Get the log property (true or false) Y layer (Y axis) with a specific Y ID or false if not found
     * @param yAxisID the y-axis ID
     */
    bool IsLogYaxis(const int yAxisID)
    {
      assert(m_AxisDataYList.count(yAxisID) != 0);
      mpScaleY* yAxis = GetLayerYAxis(yAxisID);
      if (yAxis)
        return yAxis->IsLogAxis();
      else
        return false;
    }

    /**
     * Enable or disable logarithmic scaling on the X axis.
     * @param log if true, y-axis is logarithmic
     */
    void SetLogXaxis(const bool log)
    {
      if (m_AxisDataX.axis)
      	static_cast<mpScaleX*>(m_AxisDataX.axis)->SetLogAxis(log);
    }

    /**
     * Set the log property (true or false) for a Y layer (Y axis) given by is ID
     * @param yAxisID the y-axis ID
     * @param log if true, y-axis is logarithmic
     */
    void SetLogYaxis(const int yAxisID, const bool log)
    {
      mpScaleY* yAxis = GetLayerYAxis(yAxisID);
      if (yAxis)
        yAxis->SetLogAxis(log);
    }

    /**
     * Is mouse magnetization enabled?
     * Useful to read the position on the axes.
     */
    bool GetMagnetize() const
    {
      return m_magnet.IsEnabled();
    }

    /// Enable or disable mouse-position magnet lines (cross-hairs) in the plot area.
    void SetMagnetize(const bool mag)
    {
      m_magnet.Enable(mag);
    }

    /**
     * Set the type of action for the left mouse button
     * @param action Left mouse button action
     */
    void SetMouseLeftDownAction(const mpMouseButtonAction action)
    {
      m_mouseLeftDownAction = action;
    }

    /**
     * Returns the type of action for the left mouse button
     * @return Left mouse button action
     */
    mpMouseButtonAction GetMouseLeftDownAction() const
    {
      return m_mouseLeftDownAction;
    }

    /**
     * Returns current mouse position in window
     * @return Mouse position
     */
    wxPoint GetMousePosition() const
    {
      return m_mousePos;
    }

    /**
     * Returns moving info layer
     * @return Moving info layer
     */
    mpInfoLayer* GetMovingInfoLayer() const
    {
      return m_movingInfoLayer;
    }

#if defined(MP_ENABLE_CONFIG) || defined(ENABLE_MP_CONFIG)
    /**
     * Give access to the config dialog window
     * @param : Create. Create the dialog if not exist (default false)
     */
    MathPlotConfigDialog* GetConfigWindow(bool Create = false);
#endif // MP_ENABLE_CONFIG

    /**
     * Refresh the config window if present. Never creates or shows the dialog;
     * if no config window exists yet it simply returns.
     * @param layerType the type of layer to see the good page in the window
     * @param param specific parameter for the page (e.g. series index, or Y-axis ID for
     *              mpLAYER_AXIS where a negative value keeps the current axis selection)
     */
    void RefreshConfigWindow(mpLayerType layerType = mpLAYER_UNDEF, int param = -1);

    /**
     * Opens the configuration window, creating it lazily on first use.
     * @param layerType optional layer type to select the matching page.
     *                  mpLAYER_UNDEF (default) keeps the last shown page.
     * @param param specific parameter for the page (e.g. series index, or Y-axis ID for
     *              mpLAYER_AXIS where a negative value keeps the current axis selection)
     */
    void OpenConfigWindow(mpLayerType layerType = mpLAYER_UNDEF, int param = -1);

    /**
     * Deletes configuration window
     */
    void DeleteConfigWindow(void);

    /**
     * Paint handler which plot all attached layers, with possibility to chose type of DC
     * @param dc Either wxPaintDC or wxAutoBufferedPaintDC
     */
    void Paint(wxDC& dc);

    /**
     * Draw fast moving objects as a overlay on top of the buffered DC,
     * without having to re-draw all layers
     */
    void RenderOverlays(wxDC& dc);

    /**
     * Give a direct access to the memory DC to draw in the buffered bitmap
     * You need release the bitmap after use
     * @return the memory DC
     */
    wxMemoryDC *GetMemoryDC(void)
    {
      m_buff_dc.SelectObject(m_buff_bmp);
      return &m_buff_dc;
    }

  protected:
    void BindEvents(void);                                        //!< Connect all events
    virtual void OnPaint(wxPaintEvent &event);                    //!< Paint handler, will plot all attached layers
    virtual void OnSize(wxSizeEvent &event);                      //!< Size handler, will update scroll bar sizes
    virtual void OnShowPopupMenu(wxMouseEvent &event);            //!< Mouse handler, will show context menu
    virtual void OnCenter(wxCommandEvent &event);                 //!< Center handler
    virtual void OnFit(wxCommandEvent &event);                    //!< Fit handler
    virtual void OnToggleGrids(wxCommandEvent &event);            //!< Toggle Grids handler
    virtual void OnToggleCoords(wxCommandEvent &event);           //!< Toggle Coords handler
    virtual void OnScreenShot(wxCommandEvent &event);             //!< ScreenShot handler
    virtual void OnFullScreen(wxCommandEvent &event);             //!< FullScreen handler
#if defined(MP_ENABLE_CONFIG) || defined(ENABLE_MP_CONFIG)
    virtual void OnConfiguration(wxCommandEvent &event);          //!< Configuration window handler
#endif // MP_ENABLE_CONFIG
    virtual void OnLoadFile(wxCommandEvent &event);               //!< Load File handler
    virtual void OnZoomIn(wxCommandEvent &event);                 //!< Zoom In handler
    virtual void OnZoomOut(wxCommandEvent &event);                //!< Zoom Out handler
    virtual void OnLockAspect(wxCommandEvent &event);             //!< Lock Aspect handler
    virtual void OnMouseHelp(wxCommandEvent &event);              //!< Help handler
    virtual void OnMouseLeftDown(wxMouseEvent &event);            //!< Mouse left click (for rect zoom)
    virtual void OnMouseLeftDoubleClick(wxMouseEvent &event);     //!< Mouse left double click (opens the configuration window of a Y-axis)
    virtual void OnMouseRightDown(wxMouseEvent &event);           //!< Mouse handler, for detecting when the user drags with the right button or just "clicks" for the menu
    virtual void OnMouseMove(wxMouseEvent &event);                //!< Mouse handler for mouse motion (for pan)
    virtual void OnMouseLeftRelease(wxMouseEvent &event);         //!< Mouse left click (for rect zoom)
    virtual void OnMouseWheel(wxMouseEvent &event);               //!< Mouse handler for the wheel
    virtual void OnMouseLeave(wxMouseEvent &event);               //!< Mouse handler for mouse motion (for pan)
    bool CheckUserMouseAction(wxMouseEvent &event);               //!< Check if a user mouse action is required
    virtual void OnScrollThumbTrack(wxScrollWinEvent &event);     //!< Scroll thumb on scroll bar moving
    virtual void OnScrollPageUp(wxScrollWinEvent &event);         //!< Scroll page up
    virtual void OnScrollPageDown(wxScrollWinEvent &event);       //!< Scroll page down
    virtual void OnScrollLineUp(wxScrollWinEvent &event);         //!< Scroll line up
    virtual void OnScrollLineDown(wxScrollWinEvent &event);       //!< Scroll line down
    virtual void OnScrollTop(wxScrollWinEvent &event);            //!< Scroll to top
    virtual void OnScrollBottom(wxScrollWinEvent &event);         //!< Scroll to bottom

    /** Update scrolling state from a scrollbar position/orientation pair. */
    void DoScrollCalc(const int position, const int orientation);

    /** Zoom in or out X around a X position. Is the position is not set, it will zoom around center.
     * @param zoomIn Zoom in or zoom out boolean
     * @param staticXpixel Optional center position (default MP_ZOOM_AROUND_CENTER)
     */
    void DoZoomXCalc(bool zoomIn, wxCoord staticXpixel = MP_ZOOM_AROUND_CENTER);

    /** Zoom in or out Y around a Y position. Is the position is not set, it will zoom around center.
     * An optional Y-axis ID can be passe to only zoom a specific Y-axis
     * @param zoomIn Zoom in or zoom out boolean
     * @param staticYpixel Optional center position
     * @param yAxisID Optional Y-axis ID used to specify which Y-axis to zoom
     */
    void DoZoomYCalc(bool zoomIn, wxCoord staticYpixel = MP_ZOOM_AROUND_CENTER, mpOptional_int yAxisID = std::nullopt);

    /** Set the m_scaleX directly to fixed zoom level, but also adjust m_posX to to make
     * the zoom around center
     * @param scaleX value
     */
    void SetScaleXAndCenter(double scaleX);

    /** Set the m_scaleY directly to fixed zoom level, but also adjust m_posY to to make
     * the zoom around center
     * @param scaleY value
     * @param yAxisID ID used to specify which Y-axis to set
     */
    void SetScaleYAndCenter(double scaleY, int yAxisID);

    /** zoom action
     * @param zoomIn if true then zoom in else zoom out
     * @param centerPoint the focus point on which we zoom
     */
    void Zoom(bool zoomIn, const wxPoint &centerPoint);

    /** Set bounding box 'm_bound' to contain all visible plots of this mpWindow.
     * @return true if there valid bounding box set in m_bounds. */
    virtual bool UpdateBBox();

    /** Draws the box zoom selection rectangle
     * @param dc the device content where to plot
     */
    void DrawBoxZoom(wxDC& dc);

    /** Function to initialize all variables to their default values
     * This function is called in mpWindow constructor and should not be used anymore
     */
    void InitParameters();

    wxTopLevelWindow* m_parent;  //!< Pointer to the top-level window containing the plot (used for fullscreen)
    bool m_fullscreen;           //!< Boolean value indicating that we are in fullscreen mode (default false)

    mpLayerList m_layers;        //!< List of attached plot layers
    mpAxisData m_AxisDataX;      //!< Axis data for the X direction
    mpAxisList m_AxisDataYList;  //!< List of axis data for the Y direction

    wxMenu m_popmenu;       //!< Canvas' context menu
    bool m_lockaspect;      //!< Scale aspect is locked or not
    wxColour m_bgColour;    //!< Background Colour
    wxColour m_marginColour; //!< Margin background Colour
    wxColour m_fgColour;    //!< Foreground Colour
    wxColour m_axColour;    //!< Axes Colour
    bool m_drawBox;         //!< Draw box of the plot bound. Default true

    int m_scrX;             //!< Current view's X dimension in DC units, including all scales, margins
    int m_scrY;             //!< Current view's Y dimension
    int m_clickedX;         //!< Last mouse click X position, for centering and zooming the view
    int m_clickedY;         //!< Last mouse click Y position, for centering and zooming the view

    mpRect m_margin;                    //!< Margin around the plot including Y-axis
    mpRect m_marginOuter;               //!< Margin around the plot exluding Y-axis. Default 50
    int m_extraMargin;                  //!< Extra margin around the plot. Default 8

    mpRect m_plotBoundariesMargin;      //!< The size of the plot with the margins. Calculated
    wxRect m_PlotArea;                  //!< The full size of the plot with m_extraMargin

    int m_last_lx;                      //!< Last logical X origin, used for double buffering.
    int m_last_ly;                      //!< Last logical Y origin, used for double buffering.
    wxBitmap m_buff_bmp;                //!< Bmp for double buffering
    wxMemoryDC m_buff_dc;               //!< DC for double buffering
    bool m_cacheDirty;                  //!< Indicate that the cached buffer m_buff_bmp need to be re-created
    bool m_enableBufferedPaintDC;       //!< For auto DC double buffering
    bool m_enableMouseNavigation;       //!< For pan/zoom with the mouse.
    mpMouseButtonAction m_mouseLeftDownAction;  //!< Type of action for left mouse button
    bool m_mouseMovedAfterRightClick;   //!< If the mouse does not move after a right click, then the context menu is displayed.
    wxPoint m_mousePos;                 //!< Current mouse position in window
    wxPoint m_mouseRClick;              //!< For the right button "drag" feature
    wxPoint m_mouseLClick;              //!< Starting coords for rectangular zoom selection
    double m_mouseScaleX;               //!< Store current X-scale, used as reference during drag zooming
    std::unordered_map<int, double> m_mouseScaleYList;  //!< Store current Y-scales, used as reference during drag zooming
    mpOptional_int m_mouseYAxisID;      //!< Indicate which ID of Y-axis the mouse was on during zoom/pan
    bool m_enableScrollBars;            //!< Enable scrollbar in plot window (default false)
    bool m_autoFit;                     //!< Automatically fit plot when hiding / showing axis and series
    mpInfoLayer* m_movingInfoLayer;     //!< For moving info layers over the window area
    mpInfoCoords* m_InfoCoords;         //!< Pointer to the optional info coords layer
    mpInfoLegend* m_InfoLegend;         //!< Pointer to the optional info legend layer

    bool m_boxZoomActive;               //!< Indicate if box zoom is active

    mpMagnet m_magnet;                  //!< For mouse magnetization

    wxBitmap* m_Screenshot_bmp;         //!< For clipboard, save and print

    wxString m_wildcard;                //!< For loadfile() function when we use wxFileDialog
    wxString m_DefaultDir;              //!< The default directory for wxFileDialog

#if defined(MP_ENABLE_CONFIG) || defined(ENABLE_MP_CONFIG)
    MathPlotConfigDialog* m_configWindow = nullptr;  //!< For the config dialog
#endif // MP_ENABLE_CONFIG
    bool m_openConfigWindowPending = false;  //!< Only used with config window: indicate if user potentialy want to open the config window
    int m_infoLegendSelectedSeries;          //!< Only used with config window: the selected series in info legend

    mpOnDeleteLayer m_OnDeleteLayer = nullptr;          //!< Event when we delete a layer
    mpOnUserMouseAction m_OnUserMouseAction = nullptr;  //!< Event when we have a mouse click

    /// To be notified of displayed bounds changes (after user zoom etc),
    /// override this callback in your derived class and look at the new value of m_desired.
    /// Useful for keeping multiple plots in sync when user zooms.
    virtual void DesiredBoundsHaveChanged() {};

  private:
    /// Report any change of desired display bounds to user's derived class (for example during zoom).
    void CheckAndReportDesiredBoundsChanges();

    /*! Generates a new unique Y-axis ID by finding the largest
     * used ID and incrementing by 1
     @return New generated Y-axis ID
     */
    unsigned int GetNewAxisDataID(void)
    {
      int newID = 0;
      for (const auto& [m_yID, m_yData] : m_AxisDataYList)
      {
        if(m_yData.axis)
        {
          // This ID is used by an axis. Make sure the new ID is larger
          newID = std::max(newID, m_yID + 1);
        }
      }
      return newID;
    }

  DECLARE_DYNAMIC_CLASS_MATHPLOT(mpWindow);

    // To have direct access to m_Screenshot_dc
    friend mpPrintout;
};

//-----------------------------------------------------------------------------
// mpText - provided by Val Greene
//-----------------------------------------------------------------------------

/** Plot layer implementing a text string.
 The text is plotted in two ways :
 first : using a percentage system 0-100%, so the actual
 coordinates for the location are not required, and the text stays on the plot
 reguardless of the other layers location and scaling factors.
 second : center of a margin
 */
class WXDLLIMPEXP_MATHPLOT mpText: public mpLayer
{
  public:
    /** Default constructor.
     */
		explicit mpText(const wxString &name = wxEmptyString) : mpLayer(mpLAYER_TEXT)
    {
      m_subtype = mptText;
      SetName(name);
      m_offsetx = 5;
      m_offsety = 50;
      m_location = mpMarginUser;
      m_ZIndex = mpZIndex_TEXT;
    }

    /** @param name text to be drawn in the plot
     @param offsetx holds offset for the X location in percentage (0-100)
     @param offsety holds offset for the Y location in percentage (0-100) */
    mpText(const wxString &name, int offsetx, int offsety);

    /** @param name text to be displayed
     @param marginLocation location in the margin
     */
    mpText(const wxString &name, mpLocation marginLocation);

    /** Text Layer has not bounding box. @sa mpLayer::HasBBox
     @return always \a FALSE */
    bool HasBBox() override
    {
      return false;
    }

    /** Set the location of the box
     */
    void SetLocation(const mpLocation location)
    {
      m_location = location;
    }

    /** Returns the location of the box
     @return location */
    mpLocation GetLocation() const
    {
      return m_location;
    }

    /** Set offset
     */
    void SetOffset(const int offX, const int offY)
    {
      m_offsetx = offX;
      m_offsety = offY;
    }

    /** Get the offset */
    void GetOffset(int *offX, int *offY) const
    {
      *offX = m_offsetx;
      *offY = m_offsety;
    }

  protected:
    int m_offsetx;  //!< Holds offset for X in percentage
    int m_offsety;  //!< Holds offset for Y in percentage
    mpLocation m_location;  //!< The location of the text @sa mpLocation

    /** Text Layer plot handler.
     This implementation will plot text adjusted to the visible area. */
    void DoPlot(wxDC &dc, mpWindow &w) override;

  private:
    DECLARE_DYNAMIC_CLASS_MATHPLOT(mpText);
};

/** Plot layer implementing a simple title.
 * Title is placed in center top margin
 */
class WXDLLIMPEXP_MATHPLOT mpTitle: public mpText
{
  public:
    /** Default constructor.
     */
    mpTitle();

    /** @param name text to be drawn for the title of the plot
     */
    explicit mpTitle(const wxString &name) :
        mpText(name, mpMarginTopCenter)
    {
      m_subtype = mptTitle;
      SetPen(*wxWHITE_PEN);
      SetBrush(*wxWHITE_BRUSH);
    }

  private:
    DECLARE_DYNAMIC_CLASS_MATHPLOT(mpTitle);
};

//-----------------------------------------------------------------------------
// mpPrintout - provided by Davide Rondini
//-----------------------------------------------------------------------------

/** Printout class used by mpWindow to draw in the objects to be printed.
 The object itself can then used by the default wxWidgets printing system
 to print mppWindow objects.
 */
class WXDLLIMPEXP_MATHPLOT mpPrintout: public wxPrintout
{
  public:
    mpPrintout() = default;

     /** Construct a printout helper for a plot window.
     * @param drawWindow Window to print.
     * @param title Print job title.
     * @param factor Stretch factor used for printing.
     */
    explicit mpPrintout(mpWindow *drawWindow, const wxString &title = _T("wxMathPlot print output"), int factor = 2);
    ~mpPrintout() override = default;

    /** Set whether the plot has already been drawn on the current printout.
     * @param drawState True if the plot has already been drawn on the current page.
     */
    void SetDrawState(const bool drawState)
    {
      drawn = drawState;
    }

    /// Render the requested print page.
    bool OnPrintPage(int page) override;
    /// Does this page exist?
    bool HasPage(int page) override;

    /** @param factor to reduce the size of the area of the plot
     */
    void SetFactor(const int factor)
    {
      stretch_factor = factor;
    }

  private:
    bool drawn = false;
    mpWindow* plotWindow = nullptr;
    int stretch_factor = 2;  // To reduce the size of plot

  DECLARE_DYNAMIC_CLASS_MATHPLOT(mpPrintout);
};

//-----------------------------------------------------------------------------
// mpMovableObject  - provided by Jose Luis Blanco
//-----------------------------------------------------------------------------
/** This virtual class represents objects that can be moved to an arbitrary 2D location+rotation.
 *  The current transformation is set through SetCoordinateBase.
 *  To ease the implementation of descendent classes, mpMovableObject will
 *  be in charge of Bounding Box computation and layer rendering, assuming that
 *  the object updates its shape in m_shape_xs & m_shape_ys.
 *  We derive from mpFunction to have symbol and continuity properties
 */
class WXDLLIMPEXP_MATHPLOT mpMovableObject: public mpFunction
{
  public:
    /** Default constructor (sets mpMovableObject location and rotation to (0,0,0))
     */
    mpMovableObject() :
        m_reference_x(0), m_reference_y(0), m_reference_phi(0), m_shape_xs(0), m_shape_ys(0)
    {
      assert(m_type == mpLAYER_PLOT); // m_type is already set to mpLAYER_PLOT in default-arg mpFunction ctor: m_type = mpLAYER_PLOT;
      m_subtype = mpfMovable;
    }

    ~mpMovableObject() override = default;

    /** Get the current coordinate transformation.
     */
    void GetCoordinateBase(double &x, double &y, double &phi) const
    {
      x = m_reference_x;
      y = m_reference_y;
      phi = m_reference_phi;
    }

    /** Set the coordinate transformation (phi in radians, 0 means no rotation).
     */
    void SetCoordinateBase(const double x, const double y, const double phi = 0)
    {
      m_reference_x = x;
      m_reference_y = y;
      m_reference_phi = phi;
      m_flags = mpALIGN_SW;
      ShapeUpdated();
    }

    bool HasBBox() override
    {
      return m_trans_shape_xs.size() != 0;
    }

    /** Get inclusive left border of bounding box.
     */
    double GetMinX() override
    {
      return m_bbox_x.min;
    }

    /** Get inclusive right border of bounding box.
     */
    double GetMaxX() override
    {
      return m_bbox_x.max;
    }

    /** Get inclusive bottom border of bounding box.
     */
    double GetMinY() override
    {
      return m_bbox_y.min;
    }

    /** Get inclusive top border of bounding box.
     */
    double GetMaxY() override
    {
      return m_bbox_y.max;
    }

  protected:

    /** The coordinates of the object (orientation "phi" is in radians).
     */
    double m_reference_x;    //!< Current object X position in plot coordinates.
    double m_reference_y;    //!< Current object Y position in plot coordinates.
    double m_reference_phi;  //!< Current object rotation angle in radians.

    void DoPlot(wxDC &dc, mpWindow &w) override;

    /** A method for 2D translation and rotation, using the current transformation stored in m_reference_x,m_reference_y,m_reference_phi.
     */
    void TranslatePoint(double x, double y, double &out_x, double &out_y) const;

    // the object points, in local coordinates (to be transformed by the current transformation).
    std::vector<double> m_shape_xs;  //!< Shape vertices in object-local X coordinates.
    std::vector<double> m_shape_ys;  //!< Shape vertices in object-local Y coordinates.

    // The buffer for the translated & rotated points (to avoid recomputing them with each mpWindow refresh).
    std::vector<double> m_trans_shape_xs;  //!< Transformed shape vertices in X coordinates.
    std::vector<double> m_trans_shape_ys;  //!< Transformed shape vertices in Y coordinates.

    /** The precomputed bounding box:
     * @sa ShapeUpdated
     */
    mpRange<double> m_bbox_x;   //!< Range of bounding box on x direction
    mpRange<double> m_bbox_y;   //!< Range of bounding box on y direction

    /** Must be called by the descendent class after updating the shape (m_shape_xs/ys), or when the transformation changes.
     *  This method updates the buffers m_trans_shape_xs/ys, and the precomputed bounding box.
     */
    void ShapeUpdated();

  private:
    DECLARE_DYNAMIC_CLASS_MATHPLOT(mpMovableObject);
};

//-----------------------------------------------------------------------------
// mpCovarianceEllipse  - provided by Jose Luis Blanco
//-----------------------------------------------------------------------------
/** A 2D ellipse, described by a 2x2 covariance matrix.
 *  The relation between the multivariate Gaussian confidence interval and
 *   the "quantiles" in this class is:
 *     - 1 : 68.27% confidence interval
 *     - 2 : 95.45%
 *     - 3 : 99.73%
 *     - 4 : 99.994%
 * For example, see https://en.wikipedia.org/wiki/Normal_distribution#Standard_deviation_and_confidence_intervals
 *
 * The ellipse will be always centered at the origin. Use mpMovableObject::SetCoordinateBase to move it.
 */
class WXDLLIMPEXP_MATHPLOT mpCovarianceEllipse: public mpMovableObject
{
  public:
    /** Default constructor.
     * Initializes to a unity diagonal covariance matrix, a 95% confidence interval (2 sigmas), 32 segments, and a continuous plot (m_continuous=true).
     */
		explicit mpCovarianceEllipse(const double cov_00 = 1, const double cov_11 = 1, const double cov_01 = 0, const double quantiles = 2, const int segments = 32,
        const wxString &layerName = _T("")) : mpMovableObject(),
        m_cov_00(cov_00), m_cov_11(cov_11), m_cov_01(cov_01), m_quantiles(quantiles), m_segments(segments)
    {
      m_continuous = true;
      m_name = layerName;
      RecalculateShape();
    }

    ~mpCovarianceEllipse() override = default;

    /** Get the confidence-interval multiplier used for the ellipse.
      * @return the quantile factor used to scale the covariance ellipse. */
    double GetQuantiles() const
    {
      return m_quantiles;
    }

    /** Set how many "quantiles" to draw, that is, the confidence interval of the ellipse (see GetQuantiles above).
     */
    void SetQuantiles(const double q)
    {
      m_quantiles = q;
      RecalculateShape();
    }

    /// Set the number of line segments used to approximate the ellipse.
    void SetSegments(const int segments)
    {
      m_segments = segments;
    }

    /// Get the number of line segments used to approximate the ellipse. */
    int GetSegments() const
    {
      return m_segments;
    }

    /** Returns the elements of the current covariance matrix:
     */
    void GetCovarianceMatrix(double &cov_00, double &cov_01, double &cov_11) const
    {
      cov_00 = m_cov_00;
      cov_01 = m_cov_01;
      cov_11 = m_cov_11;
    }

    /** Changes the covariance matrix:
     */
    void SetCovarianceMatrix(const double cov_00, const double cov_01, const double cov_11)
    {
      m_cov_00 = cov_00;
      m_cov_01 = cov_01;
      m_cov_11 = cov_11;
      RecalculateShape();
    }

  protected:
    /** The elements of the matrix (only 3 since cov(0,1)=cov(1,0) in any positive definite matrix).
     */
    double m_cov_00;  //!< Covariance matrix element (0,0).
    double m_cov_11;  //!< Covariance matrix element (1,1).
    double m_cov_01;  //!< Covariance matrix element (0,1), equal to element (1,0).
    double m_quantiles;  //!< Confidence-interval multiplier used when drawing the ellipse.

    /** The number of line segments that build up the ellipse.
     */
    int m_segments;

    /** Called to update the m_shape_xs, m_shape_ys vectors, whenever a parameter changes.
     */
    void RecalculateShape();

  private:
    DECLARE_DYNAMIC_CLASS_MATHPLOT(mpCovarianceEllipse);
};

//-----------------------------------------------------------------------------
// mpPolygon - provided by Jose Luis Blanco
//-----------------------------------------------------------------------------
/** An arbitrary polygon, descendant of mpMovableObject.
 *  Use "setPoints" to set the list of N points. This class also can draw non-closed polygons by
 *   passing the appropriate parameters to "setPoints". To draw a point-cloud, call "SetContinuity(false)".
 */
class WXDLLIMPEXP_MATHPLOT mpPolygon: public mpMovableObject
{
  public:
    /** Default constructor.
     */
    explicit mpPolygon(const wxString &layerName = _T("")) : mpMovableObject()
    {
      m_continuous = true;
      m_name = layerName;
    }

    ~mpPolygon() override = default;

    /** Set the points in the polygon.
     * @param points_xs  The X coordinates of the points.
     * @param points_ys  The Y coordinates of the points.
     * @param closedShape If set to true, an additional segment will be added from the last to the first point.
     */
    void setPoints(const std::vector<double> &points_xs, const std::vector<double> &points_ys, bool closedShape = true);

  private:
    DECLARE_DYNAMIC_CLASS_MATHPLOT(mpPolygon);
};

//-----------------------------------------------------------------------------
// mpBitmapLayer - provided by Jose Luis Blanco
//-----------------------------------------------------------------------------
/** A layer that allows you to have a bitmap image printed in the mpWindow.
 Use SetBitmap() to load the image in the right place.
 You can retrieve the image from the layer at anytime you want with getBitmapCopy()
 */
class WXDLLIMPEXP_MATHPLOT mpBitmapLayer: public mpLayer
{
  public:
    /** Default constructor.
     */
    mpBitmapLayer() : mpLayer(mpLAYER_BITMAP)
    {
      m_validImg = false;
      m_bitmapChanged = false;
      m_scaledBitmap_offset_x = m_scaledBitmap_offset_y = 0;
    }

    ~mpBitmapLayer() override = default;

    /** Returns a copy of the current bitmap assigned to the layer.
     */
    void GetBitmapCopy(wxImage &outBmp) const;

    /** Change the bitmap associated with the layer (to update the screen, refresh the mpWindow).
     *  @param inBmp The bitmap to associate. A copy is made, thus it can be released after calling this.
     *  @param x The left corner X coordinate (in plot units).
     *  @param y The top corner Y coordinate (in plot units).
     *  @param lx The width in plot units.
     *  @param ly The height in plot units.
     */
    void SetBitmap(const wxImage &inBmp, double x, double y, double lx, double ly);

    /** Get inclusive left border of bounding box.
     */
    double GetMinX() override
    {
      return m_bitmapX.min;
    }

    /** Get inclusive right border of bounding box.
     */
    double GetMaxX() override
    {
      return m_bitmapX.max;
    }

    /** Get inclusive bottom border of bounding box.
     */
    double GetMinY() override
    {
      return m_bitmapY.min;
    }

    /** Get inclusive top border of bounding box.
     */
    double GetMaxY() override
    {
      return m_bitmapY.max;
    }

  protected:

    /** The internal copy of the Bitmap:
     */
    wxImage m_bitmap;
    wxBitmap m_scaledBitmap;  //!< Cached scaled bitmap used for drawing.
    wxCoord m_scaledBitmap_offset_x;  //!< Cached X pixel offset used when drawing the scaled bitmap.
    wxCoord m_scaledBitmap_offset_y;  //!< Cached Y pixel offset used when drawing the scaled bitmap.
    bool m_validImg;       //!< True when the source image is valid and ready to draw.
    bool m_bitmapChanged;  //!< True when the cached scaled bitmap must be regenerated.

    /** The shape of the bitmap:
     */
    mpRange<double> m_bitmapX;  //!< Range of the bitmap on x direction
    mpRange<double> m_bitmapY;  //!< Range of the bitmap on y direction

    void DoPlot(wxDC &dc, mpWindow &w) override;

  private:
    DECLARE_DYNAMIC_CLASS_MATHPLOT(mpBitmapLayer);
};

// utility class

/// Enumeration of classic colour
typedef enum __mp_Colour
{
  mpBlue,
  mpRed,
  mpGreen,
  mpPurple,
  mpYellow,
  mpFuchsia,
  mpLime,
  mpAqua,
  mpOlive
} mpColour;

/**
 * Create a wxColour
 * id is the number of the colour : blue, red, green, ...
 */
class WXDLLIMPEXP_MATHPLOT wxIndexColour: public wxColour
{
  public:
    /**
     * Constructor
     * @param id the index in the mpColour list. @sa mpColour
     */
    explicit wxIndexColour(const unsigned int id)
    {
#ifdef _WIN32
      auto GetRandomColor = []() {
        return (rand() * 255) / RAND_MAX;
      };
#else
      auto GetRandomColor = []() {
        return (random() * 255) / RAND_MAX;
      };
#endif
      switch (id)
      {
        case 0:
          this->Set(0, 0, 255);
          break;  // Blue
        case 1:
          this->Set(255, 0, 0);
          break;  // Red
        case 2:
          this->Set(0, 128, 0);
          break;  // Green
        case 3:
          this->Set(128, 0, 128);
          break;  // Purple
        case 4:
          this->Set(255, 255, 0);
          break;  // Yellow
        case 5:
          this->Set(255, 0, 255);
          break;  // Fuchsia
        case 6:
          this->Set(0, 255, 0);
          break;  // Lime
        case 7:
          this->Set(0, 255, 255);
          break;  // Aqua/Cyan
        case 8:
          this->Set(128, 128, 0);
          break;  // Olive
        default:
          this->Set((ChannelType) (GetRandomColor()), (ChannelType) (GetRandomColor()), (ChannelType) (GetRandomColor()));
      }
    }
};

/** @} */

// ---------------------------------------------------------------------
#if defined(MP_ENABLE_NAMESPACE) || defined(ENABLE_MP_NAMESPACE)
  }// namespace MathPlot
#endif // MP_ENABLE_NAMESPACE

#endif // MATHPLOT_H_INCLUDED
