#ifndef MOZC_RENDERER_WIN32_PANEL_WINDOW_H_
#define MOZC_RENDERER_WIN32_PANEL_WINDOW_H_

#include <windows.h>
#include <atlbase.h>
#include <atlwin.h>

#include <cstdint>
#include <memory>

#include "renderer/win32/text_renderer.h"
#include "renderer/win32/win32_renderer_util.h"

namespace mozc::renderer::win32 {

using PanelWindowTraits = ATL::CWinTraits<
    WS_POPUP | WS_DISABLED,
    WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_TOPMOST |
        WS_EX_NOACTIVATE | WS_EX_TRANSPARENT>;

// Kanda: window for the emoji/kaomoji panel. It is shown while
// Output::kanda_panel_visible is set in the renderer command and hidden
// otherwise. The panel content (category tabs and entries) is not
// implemented yet; the window currently draws a placeholder label only.
class PanelWindow : public ATL::CWindowImpl<PanelWindow, ATL::CWindow,
                                            PanelWindowTraits> {
 public:
  DECLARE_WND_CLASS_EX(L"KandaPanelWindow", CS_SAVEBITS, COLOR_WINDOW);
  BEGIN_MSG_MAP(PanelWindow)
    MESSAGE_HANDLER(WM_PAINT, OnPaint)
    MESSAGE_HANDLER(WM_ERASEBKGND, OnEraseBkgnd)
  END_MSG_MAP()

  void Initialize(HWND owner);
  void Destroy();
  void Hide();
  void OnUpdate(const commands::RendererCommand& command,
                const LayoutManager& layout);

 private:
  LRESULT OnPaint(UINT, WPARAM, LPARAM, BOOL&);
  LRESULT OnEraseBkgnd(UINT, WPARAM, LPARAM, BOOL&);
  bool RenderAndPresent();

  std::unique_ptr<TextRenderer> text_renderer_;
  uint32_t dpi_ = 96;
  int width_ = 0;
  int height_ = 0;
};

}  // namespace mozc::renderer::win32
#endif  // MOZC_RENDERER_WIN32_PANEL_WINDOW_H_
