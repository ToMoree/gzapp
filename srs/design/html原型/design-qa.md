# Design QA

**Source visual truth path**

- `C:\Users\R9000P\AppData\Local\Temp\codex-clipboard-8d46f889-e1ce-4707-8ea6-0ce5cb0210ce.png`
- `C:\Users\R9000P\AppData\Local\Temp\codex-clipboard-4be7d091-aab0-46c9-803b-d33fef8f4e8c.png`

**Implementation**

- Local preview: `http://127.0.0.1:4173/`
- Intended mobile viewport: iPhone 393 × 852 CSS px and Pixel 10 427 × 952 CSS px, deviceScaleFactor 1.
- State: home page with active project and two paused projects; yarn/hook metadata is present on the first two and absent on the third.

**Evidence status**

- Source images are visible in the conversation, but direct filesystem reopening was denied by Windows sandbox ACL.
- Production build passed and local preview returned successfully.
- Browser-rendered implementation screenshot is unavailable: the in-app Browser bootstrap was denied by Windows sandbox ACL.
- Local Playwright fallback could not launch because its Chromium executable is not installed. The user did not authorize switching away from the required in-app Browser surface.
- Because no browser-rendered screenshot exists, source and implementation pixel dimensions cannot be normalized or put into the required same-input visual comparison.

**Findings**

- [P1] Browser visual comparison is blocked.
  Location: full homepage and mobile device states.
  Evidence: source reference exists, but implementation capture could not be produced by the selected Browser surface.
  Impact: typography, crop, spacing rhythm, colors, image treatment, and copy cannot receive the required evidence-based fidelity pass.
  Fix: reconnect the Codex in-app Browser, capture `[data-phone-screen]` at 393 × 852, combine it with the reference image, then run the comparison loop.

**Required fidelity surfaces**

- Fonts and typography: implemented with Songti-style display fallbacks and system sans-serif UI text; browser comparison blocked.
- Spacing and layout rhythm: implemented with mobile-first 4/8-derived spacing, safe-area padding, fixed bottom navigation, and 375 px/landscape rules; browser comparison blocked.
- Colors and visual tokens: implemented with warm ivory and sage semantic tokens; browser comparison blocked.
- Image quality and asset fidelity: project-bound generated crochet texture is installed and color-tinted per pattern; browser crop/sharpness comparison blocked.
- Copy and content: matches the confirmed Chinese interaction requirements and reference homepage structure; browser wrapping comparison blocked.

**Primary interactions tested**

- TypeScript and Vite production build: passed.
- Mobile runtime integrity: passed for 28 protected files.
- Sites packaging tests: 4 passed.
- Runtime browser tests: not executed because Playwright Chromium is absent.
- In-app Browser navigation, interaction, console inspection, and screenshots: blocked by sandbox ACL.

**Comparison history**

- Iteration 1: no valid browser screenshot could be captured, so no visual fix loop was possible.

**Implementation checklist**

- Reconnect in-app Browser.
- Capture the homepage at the iPhone viewport.
- Test bottom navigation, project detail, edit restriction, editor validation, mode persistence, OCR review zoom, and share selection.
- Check console errors.
- Compare source and implementation in one visual input and resolve P0/P1/P2 differences.

**Follow-up polish**

- Replace the generated raster texture with the user's final SVG texture set when supplied.
- Validate Dynamic Type / largest text size on both device presets.

final result: blocked
