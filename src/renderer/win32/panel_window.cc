#include "renderer/win32/panel_window.h"

#include <algorithm>
#include <cstdint>

#include "base/coordinates.h"
#include "base/win32/win_util.h"
#include "renderer/win32/win32_dpi_util.h"

namespace mozc::renderer::win32 {
namespace {

// Placeholder panel geometry in DIPs. The real panel will size itself
// from its category/entry content once that is implemented.
constexpr int kPanelWidthDip = 240;
constexpr int kPanelHeightDip = 120;
constexpr int kPanelGapDip = 4;

// Resolves the on-screen anchor for the panel: the bottom-left of the
// preedit rectangle when available, otherwise the composition target.
// Returns false when no anchor can be determined.
bool ReadAnchor(const commands::RendererCommand& command,
                const LayoutManager& layout, POINT* position,
                int* line_height) {
  if (command.has_preedit_rectangle()) {
    const auto& box = command.preedit_rectangle();
    if (box.bottom() > box.top()) {
      RECT r{box.left(), box.top(), box.right(), box.bottom()};
      if (command.has_application_info()) {
        const auto& app = command.application_info();
        if (app.input_framework() ==
                commands::RendererCommand::ApplicationInfo::TSF &&
            app.has_target_window_handle() && app.target_window_handle()) {
          HWND window = WinUtil::DecodeWindowHandle(
              app.target_window_handle());
          RECT physical = r;
          layout.GetRectInPhysicalCoords(window, r, &physical);
          r = physical;
        }
      }
      position->x = r.left;
      position->y = r.bottom;
      *line_height = r.bottom - r.top;
      return true;
    }
  }
  if (!command.has_application_info()) return false;
  const auto& app = command.application_info();
  if (!app.has_composition_target() ||
      !app.composition_target().has_top_left()) return false;
  POINT physical{};
  int height = 0;
  if (layout.GetCompositionTargetInPhysicalCoords(app, 22, &physical,
                                                   &height) && height > 0) {
    *position = physical;
    position->y += height;
    *line_height = height;
    return true;
  }
  return false;
}

}  // namespace

void PanelWindow::Initialize(HWND owner) {
  if (!IsWindow()) Create(owner);
  ShowWindow(SW_HIDE);
}

void PanelWindow::Destroy() {
  if (IsWindow()) DestroyWindow();
}

void PanelWindow::Hide() {
  if (IsWindow()) ShowWindow(SW_HIDE);
}

void PanelWindow::OnUpdate(const commands::RendererCommand& command,
                           const LayoutManager& layout) {
  if (!IsWindow() || !command.visible() || !command.has_output() ||
      !command.output().kanda_panel_visible()) {
    Hide();
    return;
  }
  POINT anchor{};
  int line_height = 0;
  if (!ReadAnchor(command, layout, &anchor, &line_height)) {
    Hide();
    return;
  }
  RECT work{};
  if (!GetWorkingAreaFromPoint(anchor, &work)) {
    Hide();
    return;
  }
  const uint32_t previous_dpi = dpi_;
  dpi_ = GetDpiForPoint(anchor.x, anchor.y);
  if (text_renderer_ == nullptr) {
    text_renderer_ = TextRenderer::Create(dpi_);
  } else if (dpi_ != previous_dpi) {
    text_renderer_->OnDpiChanged(dpi_);
  }
  width_ = ::MulDiv(kPanelWidthDip, static_cast<int>(dpi_), 96);
  height_ = ::MulDiv(kPanelHeightDip, static_cast<int>(dpi_), 96);
  const int gap = ::MulDiv(kPanelGapDip, static_cast<int>(dpi_), 96);
  int x = anchor.x;
  int y = anchor.y + gap;
  // Keep the panel inside the working area of the anchor's monitor.
  x = std::clamp(x, static_cast<int>(work.left),
                 std::max(static_cast<int>(work.left),
                          static_cast<int>(work.right) - width_));
  if (y + height_ > work.bottom) {
    y = std::max(static_cast<int>(work.top),
                 static_cast<int>(anchor.y) - line_height - gap - height_);
  }
  const bool was_visible = IsWindowVisible();
  SetWindowPos(HWND_TOPMOST, x, y, width_, height_, SWP_NOACTIVATE);
  if (!RenderAndPresent()) {
    Hide();
    return;
  }
  if (!was_visible) {
    ShowWindow(SW_SHOWNOACTIVATE);
  }
}

LRESULT PanelWindow::OnEraseBkgnd(UINT, WPARAM, LPARAM, BOOL&) {
  return 1;
}

LRESULT PanelWindow::OnPaint(UINT, WPARAM, LPARAM, BOOL&) {
  // The layered bitmap is presented synchronously from OnUpdate. Validate
  // any redundant WM_PAINT without drawing a second, opaque surface.
  PAINTSTRUCT ps{};
  BeginPaint(&ps);
  EndPaint(&ps);
  return 0;
}

bool PanelWindow::RenderAndPresent() {
  if (!IsWindow() || width_ <= 0 || height_ <= 0 ||
      text_renderer_ == nullptr) {
    return false;
  }
  HDC screen_dc = ::GetDC(nullptr);
  if (screen_dc == nullptr) {
    return false;
  }
  HDC memory_dc = ::CreateCompatibleDC(screen_dc);
  uint32_t* pixels = nullptr;
  HBITMAP bitmap = CreateRendererLayeredWindowBitmap(
      screen_dc, width_, height_, &pixels);
  ::ReleaseDC(nullptr, screen_dc);
  if (memory_dc == nullptr || bitmap == nullptr || pixels == nullptr) {
    if (bitmap != nullptr) ::DeleteObject(bitmap);
    if (memory_dc != nullptr) ::DeleteDC(memory_dc);
    return false;
  }
  HGDIOBJ previous_bitmap = ::SelectObject(memory_dc, bitmap);
  if (previous_bitmap == nullptr || previous_bitmap == HGDI_ERROR) {
    ::DeleteObject(bitmap);
    ::DeleteDC(memory_dc);
    return false;
  }

  // Opaque placeholder surface: fill with the window color, then draw the
  // placeholder label. Per-pixel alpha is added by the border pass below.
  RECT client{0, 0, width_, height_};
  HBRUSH brush = ::CreateSolidBrush(RGB(255, 255, 255));
  ::FillRect(memory_dc, &client, brush);
  ::DeleteObject(brush);
  text_renderer_->RenderText(memory_dc, L"Kanda",
                             Rect(0, 0, width_, height_),
                             TextRenderer::FONTSET_FOOTER_LABEL);
  ::GdiFlush();

  const int radius = GetRendererWindowCornerRadiusInPixels(
      6, dpi_, width_, height_);
  ApplyRoundedRectAlphaAndBorder(pixels, width_, height_, radius, 1,
                                 RGB(160, 160, 160));
  // UpdateLayeredWindow selects the bitmap in its own DC: deselect it here.
  ::SelectObject(memory_dc, previous_bitmap);
  const bool presented = PresentRendererLayeredWindowBitmap(
      m_hWnd, bitmap, width_, height_, RendererWindowOpacityToAlpha(100));
  ::DeleteObject(bitmap);
  ::DeleteDC(memory_dc);
  return presented;
}

}  // namespace mozc::renderer::win32
