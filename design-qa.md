# Design QA

## Comparison setup

- Reference: `C:/Users/R9000P/AppData/Local/Temp/codex-clipboard-49eea48e-88cf-4479-9d70-da7808075005.jpg`
- Implementation captures: `build/design-qa/home.png`, `build/design-qa/text-import.png`, `build/design-qa/editor.png`, `build/design-qa/project-final.png`
- Reference dimensions: 1279 x 1706; it contains two framed mobile screens.
- Implementation viewport: 420 x 760 logical pixels; Windows capture including the title bar is 436 x 799 pixels.
- Checked states: empty home, pattern card, new-pattern entry, pasted-text import, editor validation, and an active project at R1.
- Scope: visual-language comparison rather than pixel-identical content cloning. The reference is a food-recording product; this app keeps its crochet workflow and data hierarchy.

## Required visual surfaces

- Typography: bold, compact page titles; clear primary/secondary hierarchy; no decorative display font dependency.
- Spacing: generous page margins, large card breathing room, consistent 8/12/16/24 spacing rhythm.
- Colors: warm near-white canvas and cards, sage-green primary actions and active state, muted orange secondary state, restrained red destructive/error state.
- Shapes: large-radius cards, pill buttons, thin low-contrast borders, floating bottom action surface.
- Assets: no food/sticker imagery was copied because it is not product content. Current screens do not require an image asset to communicate state; future pattern image cards should use real user images rather than placeholders.
- Copy: existing crochet terminology and actions remain unchanged.

## Comparison history

### Pass 1

- P2: the first canvas green was stronger than the reference. Changed the canvas to a warmer, lighter `#F4F6F1`.
- P2: compact `开始` actions collapsed to an ellipsis under Material control padding. Reduced shared button padding and widened the step action pill.
- P2: the editor source-text field was visually cramped. Added a stable preferred height and top alignment.
- P3: the implementation is intentionally less image-heavy than the reference because pattern image-card content is not yet present.

### Final assessment

- Full view: passed for the requested soft, warm, rounded, low-contrast visual language.
- Focused regions: headers, cards, primary/secondary buttons, editor fields, step status, and bottom action bar were inspected separately.
- Functional states remain visually distinct without depending on color alone: labels, button copy, card prominence, and elapsed time reinforce the state.
- Result: passed. Remaining image richness belongs to the later pattern-image-card feature, not this styling pass.
