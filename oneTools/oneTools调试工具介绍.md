# oneTools调试工具介绍PPT

> **Workspace:** c:\Users\liqih\Desktop\out\oneTools

---

**User**

Use Skill: tech-ip-deck  生成1页PPT  oneTools调试工具介绍   下载地址：`https://github.com/knowledge24h/share/tree/main/oneTools`

**Assistant**

The user wants me to use the tech-ip-deck skill to generate a 1-page PPT about oneTools debugging tool introduction, with a download address.

Let me invoke the skill.

The user wants 1 page PPT about oneTools debugging tool introduction. The skill says 5-8 pages by default, but user explicitly requests 1 page. I should honor the user's request: 1 page. Probably a single-page deck. Let me look at the workspace to understand oneTools - it's a Python debugging tool maybe.

Also deliverables: deck, covers, script. But user asked only 1 page PPT. Hmm, "生成1页PPT" - generate 1 page PPT. Maybe deliver just a 1-page pptx. But skill says 4 deliverables. The user's explicit request is 1 page PPT. I should probably produce the 1-page pptx and maybe skip covers/script? The skill says "When the user asks for a technical short-video deck, 口播文案, or vertical platform covers." The user explicitly wants 1 page. I think best: generate a single-slide 16:9 pptx deck introducing oneTools with download address. I could ask, but avoid unnecessary questions. The user said 1页PPT, so deliver exactly that.

Let me first inspect the workspace and skill scripts.

I need to understand oneTools to write accurate content. Let me read main.py, ui_main_window.py, help_content.py, config.json, and the md file.

Now let me look at plugins and tabs to understand features. But enough info exists. Let me check plugins list and maybe README absent. The user asked 1 page PPT. I need to deliver a single-page 16:9 pptx. But skill mandates thanks page as last page. With 1 page total, the single page could be a cover/intro page with download URL — arguably "1页PPT" means one content page; adding a thanks page would be 2 pages, violating explicit user request. Hmm.

The skill's non-negotiable: "固定以「谢谢」页收尾". But user explicitly says generate 1 page PPT. User instruction takes priority. I could create exactly one slide combining intro + download address. That's the cleanest.

However, maybe user expects just the deck. The skill requires covers and script — but those are for short-video packages. The user explicitly asked 1 page PPT, no script/covers. I'll honor the minimal ask: 1 slide pptx. Possibly also produce covers? "Do what has been asked; nothing more, nothing less." So only 1-page pptx.

But the skill verification requires validate.py, markitdown. Let me check skill scripts directory.

Also need pptxgenjs installed. Check node and npm availability, and pptxgenjs. Let's inspect skill scripts.

There's an app icon/PNG. Could use app_512.png on the slide. Nice.

Now, 1-page PPT. Design: 16:9 single slide, dark theme, title "oneTools 调试工具", subtitle, 4 feature cards (ADB调试/串口调试/网口调试/小工具与日志), download address at bottom, and maybe app icon. Must follow skill palette and motif (accent bar left of title, page index right-aligned). Page index "1 / 1".

Content: "一个 Windows 桌面调试工具，把 ADB、串口、网口和日志处理装进同一个窗口。" Features:
- ADB 调试：设备枚举、cmd 风格终端、持久 shell、telnet/ssh 交互直通
- 串口调试：波特率/数据位/校验位/停止位，ASC/HEX 收发，统计
- 网口调试：UDP / TCP Client / TCP Server，断线自动重连
- 小工具：CRC32/MD5/SHA1、IP 扫描、ping、日志关键字解析
Download: https://github.com/knowledge24h/share/tree/main/oneTools

Need to check pptxgenjs availability. Try node -e require. The workspace has no package.json maybe. Let's check. Also check fonts installed.

I'll write a single-page deck script in the workspace (temporary? User might want the source). Best create a `deck` folder? The skill instructs copy template into task project. But creating extra files... A build script is necessary. I'll create `deck_oneTools.js` in workspace, install pptxgenjs locally, output `oneTools_调试工具介绍.pptx`. Maybe cleanup node_modules? Installing pptxgenjs adds node_modules + package.json — extra bloat in the tool repo. Alternative: use skill's node_modules? None. Could install to a temp directory outside workspace (e.g., C:\Users\liqih\AppData\Local\Temp\techipdeck) and run script with NODE_PATH. That keeps workspace clean. The user's deliverable should be in workspace. Script can live in temp too — but script is a supporting asset; keeping it isn't requested. I'll use a temp build dir.

Wait sandbox writable dirs include AppData\Local\Temp, good. Network allowed.

Let me check fonts and pptxgenjs in temp.

Noto Sans SC is installed (OTF + VF). Noto Serif SC VF installed. Good.

Need to install pptxgenjs. Use temp dir. Let's create dir and npm init/install there.

Also design decisions. Let me plan the single slide layout carefully within 10x5.625, margins 0.55.

Single page concept: A "cover-like" intro page with feature grid. Since 1 page must carry everything.

Layout:
- Background INK.
- Top accent vertical bar at M=0.55, y=0.55, w=0.07, h=1.15.
- Eyebrow: "ONETOOLS ｜ WINDOWS 桌面调试工具" at x 0.86, y 0.5, 10.5pt MUT, letterspacing.
- Title: "oneTools 调试工具" 36-39pt serif at y 0.82. Maybe two lines? "oneTools 调试工具" fits one line at 39pt? 10 chars, width 7.5in. 39pt char ~0.54in, 10 chars = 5.4in, fits. Use 38pt.
- Subtitle single line at y 1.44: "ADB · 串口 · 网口 · 小工具，一个窗口完成日常调试。" 13pt MUT.
- Page index "1 / 1" top right.
- Right side: app icon image app_512.png at x 8.3, y 0.55, w 1.15? Icon is square with maybe dark bg. Place top-right area. But page index also there. Could place icon at x 8.35 y 0.95 w 1.05 h 1.05 while page index at y 0.5. Hmm, title area width 7.0 left. Good.
- Feature cards: 2x2 grid? Four features. Area y 2.0 to 4.35, width 8.9. Each card w 4.3, h 1.05, gap 0.3 x, 0.18 y. Cards:
  01 ADB 调试 — 设备枚举、cmd 风格终端、持久 shell、telnet/ssh 交互直通
  02 串口调试 — 波特率/数据位/校验位/停止位，ASC/HEX 收发与收发统计
  03 网口调试 — UDP / TCP Client / TCP Server，断线自动重连
  04 小工具 — CRC32/MD5/SHA1、IP 扫描、ping、日志关键字解析
- Download bar at bottom y 4.55 h 0.55: accent left bar, label "下载地址" and URL in ACC.
- Maybe version chip "V1.0.0" near eyebrow or top-right under icon.

Check y+h ≤ 5.075. Download bar y 4.5 h 0.55 -> 5.05 ok.

Cards: y 2.02 and 3.22, h 1.0 -> 4.22. Then download bar at 4.45. Good. Actually give 3 rows? no 4 cards 2x2.

Card width: CW=8.9, gap 0.32 → w=(8.9-0.32)/2=4.29. x1=0.55, x2=5.16.

Card content: number 01 accent serif 16pt; title 14.5pt bold; desc 9.5pt MUT two lines. Height 1.0: title y 0.2, desc y 0.52 h 0.4.

Maybe also include a small "免费 / 开源" chip? Not necessary.

Need to verify text fits. Use fit shrink anyway.

Also mention platform Windows and Python/PySide6? Maybe eyebrow.

Download URL is long: "https://github.com/knowledge24h/share/tree/main/oneTools" 57 chars at 13.5pt → ~57*0.11=6.3in, fits in 8.2in.

Title font: "Noto Serif SC" installed as VF. Good. Body "Noto Sans SC".

Now build. First set up temp project with pptxgenjs.

Now write the build script in temp dir. Output to workspace. Use absolute output path so npm run from project root writes there.

Let me write script.

Design details in pptxgenjs:
- pres.layout = LAYOUT_16x9 gives 10 x 5.625.
- Need shadow? Keep flat.
- Use shapes.

Feature cards with left accent bar? Motif is accent bar left of title only; cards can have thin top? Keep simple: SURF card, LINE border, number in ACC, title TXT, desc MUT.

Add small icon image on right top. app_512.png might be a logo with transparent bg? Let me view the image to check.

The icon has multi-colors (blue, green, orange) on white background. On dark background, white square would show as a white tile. Could place it on a white rounded tile? The palette forbids second accent... but an app icon is brand asset. Hmm. Using it would introduce green/orange which conflicts with "one accent only". Better skip the icon on the slide to keep strict palette. Or place the white icon on a small white rounded card in top-right — still introduces colors.

The skill palette is non-negotiable: one accent only. So no icon. Keep visual elements = cards + download bar. The page has visual elements (cards, lane). Fine.

Alternatively use icon at low opacity? No.

Now write script. Content needs accurate but concise. Let me make title:
Eyebrow: "WINDOWS 桌面调试工具 ｜ V1.0.0"
Title: "oneTools 调试工具" (maybe accent "oneTools"?) In cover style, accentLine second line. Single line mixed runs possible. Use two runs: "oneTools " in ACC, "调试工具" in TXT? The motif accent for key word. Let's do title as runs: oneTools (ACC) + " 调试工具" (TXT). 38pt.

Subtitle: "把 ADB、串口、网口与日志处理装进同一个窗口。" plus maybe "免装一堆终端，打开就能调。" Keep one line 13.5pt.

Cards:
01 ADB 调试
设备枚举与连接；cmd 风格终端；持久 shell、命令补全与 telnet/ssh 交互直通
02 串口调试
波特率 / 数据位 / 校验位 / 停止位可配；ASC / HEX 收发与包数统计
03 网口调试
UDP、TCP Client、TCP Server；连接对象选择与断线自动重连
04 小工具与日志
CRC32/MD5/SHA1 校验、IP 网段扫描、ping、日志关键字解析

Bottom: "下载地址" label and URL. Add "开源 · 免费" chip maybe.

Need to keep body ≥8.5pt. desc at 9.5.

Page index "1 / 1".

Page bottom footer maybe "Windows · Python / PySide6 · V1.0.0" at bottom? Download bar occupies. Could put version in eyebrow (V1.0.0). Good.

Let me write and run.

Layout calculations:
- M=0.55, CW=8.9.
- Accent bar: x=0.55, y=0.55, w=0.07, h=1.15.
- Eyebrow x=0.86,y=0.52,w=6,h=0.26, 10pt, MUT, charSpacing 2.5.
- Page index x=7.9,y=0.5,w=1.55,h=0.26, 9.5 DIM, right.
- Title x=0.86,y=0.84,w=7.3,h=0.62, font 38. Title line height, 0.62 enough? 38pt=0.53in, ok.
- Subtitle x=0.86,y=1.52,w=7.6,h=0.32, 13pt MUT. Accent bar ends at 1.70. Fine.
- Cards grid: y1=2.02, y2=3.20; h=1.02; gap x 0.32, w=4.29.
  Card 1 x=0.55, card2 x=5.16.
  Inside: num x0.22,y0.16,w0.5,h0.3 16pt serif ACC bold
  title x0.78,y0.16,w2.8,h0.3 14.5 bold TXT
  desc x0.22,y0.53,w=3.85,h0.4 9.5 MUT lineSpacing 13
  Maybe right-side tag? no.
- Download bar: x=0.55,y=4.48,w=8.9,h=0.55; fill 101626, line 25355C; accent left bar 0.07.
  label "下载地址" x0.28,w1.0, 9.5 DIM
  url x1.25,w6.6, 13 bold ACC
  right "GitHub" small? maybe "开源免费" chip at x7.9.
  y+h=5.03 ≤5.075 good.

Bottom margin 0.595.

Maybe add a thin "01 / 04" etc. Fine.

Cards fill SURF, line LINE. Hover none.

Write script to temp, output path `c:\Users\liqih\Desktop\out\oneTools\oneTools_调试工具介绍.pptx`. Chinese filename could be fine. Maybe use `oneTools调试工具介绍.pptx`. Use ASCII-friendly? User Chinese. Fine either. I'll use `oneTools调试工具介绍.pptx`.

Also validate via skill validate.py. Let me read validate.py to know usage.

Need python-pptx. Check python availability and module. Later.

Write deck script.

Now validate. Need python with pptx. Check python and module. Use workspace .venv? There is .venv in workspace maybe has pptx? Use `python -c "import pptx"`.

Text extracted. Need visual check. Convert pptx to png. Is LibreOffice installed? Check soffice. Or use PowerPoint COM? Let's check.

No LibreOffice. Maybe PowerPoint installed (COM). Check registry or use PowerShell COM. Since Windows user likely has Office. Let's check.

No PowerPoint. Could render with Python by reconstructing? We can at least inspect geometry. To visually verify, options:
1. Use python-pptx to render approximate? Not real.
2. Use `unoconv` no.
3. Use browser-based pptx renderer? Not available offline easily.
4. Use Aspose? no.

Could build a matching HTML preview from the same layout and screenshot it via browser, but that's extra. Better: check with a pptx-to-image API? Network allowed but uploading user's file to external service is questionable. Don't.

Alternative: use `pptxgenjs` doesn't render. Could install LibreOffice via winget? Heavy, likely not appropriate. The skill says open PNG to check; no way. But we can do a reasonable design self-check by generating a preview image using PIL that draws the same layout? That's duplicating.

Maybe there is PowerPoint Viewer? no.

Could render via `python-pptx` + `Pillow` custom renderer for shapes/text: non-trivial but a rough preview possible. Given one page, I can build a quick preview renderer using PIL that reads shapes and draws rectangles/text. But fonts, wrapping... It's approximation. Still useful to catch overlaps. Yet the layout math is simple; validator passes.

Let me check if `soffice` might be in user's AppData or Microsoft Store. Search quickly. Also check for WPS.

No renderer. Could use the deployment/browser? no.

Option: use `npm` package `pptx2png`? It uses LibreOffice. `pptxgenjs` officially can't render.

We can generate an HTML preview matching design and screenshot it with browser agent (or Playwright if installed). But that's for verification, not deliverable. However, skill's verification demands visual check. I could make a quick HTML with same coordinates scaled, screenshot via Playwright (maybe installed in environment?). Check playwright.

Actually simpler: build the preview in Python with PIL by interpreting the shapes directly from the pptx. Let me do a lightweight renderer:
- Read slide shapes via python-pptx.
- Scale 144 px/in (10in -> 1440 px, 5.625 -> 810).
- Fill rounded? only rectangles.
- Text: draw with matching font files (Noto Serif SC VF, Noto Sans SC). Need to handle runs with colors.
- Wrap text to width (for desc), vertical middle alignment.
- Use fit shrink not applied; approximate by wrapping and if overflow reduce font.
- Text frames with multiple paragraphs.

This is doable but ~100 lines. Yet potential inaccuracies. It would catch gross overlaps. The user wants result quickly. Given simple layout, maybe acceptable to skip and state "validated geometry; no renderer installed."

But skill says "never skip" visual validation. I should try. Another route: install LibreOffice via winget silently? Might take long and modify user's system — undesirable without asking.

Maybe there's a portable LibreOffice? no.

Let me do the PIL preview renderer. It's only for verification; keep in temp. Then open PNG with Read and judge. Good.

Need to handle:
- shape fill color and line
- text runs positions; alignment; valign
- font sizes, bold, colors, charSpacing (ignore), lineSpacing
- word wrap by character for Chinese and by space for Latin; mixed text mostly Chinese. Implement per-character wrap summing widths.
- paragraph breaks on "\n" and multiple runs.
- Use NotoSerifSC-VF.ttf and NotoSansSC-VF.ttf. Bold via variation? PIL variable font set_variation_by_name("Bold") maybe. Simpler use msyhbd for bold? Body bold used for URL and titles. Noto Sans SC Bold OTF exists at "C:\Windows\Fonts\Noto Sans SC Bold (TrueType).otf" - PIL can load OTF? yes FreeType supports OTF. Noto Serif SC only VF; use set_variation_by_name("Bold") fallback.

Let me write render_preview.py in temp reading the pptx and outputting preview.png at 1440x810. Use shape.left etc in EMU -> inches.

Text vertical alignment: for text frame shapes, paragraph layout. Determine box, padding default 0.05in? Our text boxes have margin 0 so no padding. Draw each paragraph at line height = fontSize*1.2 + lineSpacing handling. For valign middle, center block.

Need text fit shrink? Not implemented; if overflow, we can note. But we can draw at specified size and see.

Implement run-level drawing sequentially within paragraph: fonts may differ; just concatenate runs for layout and draw each run with its color/font.

For wrapping, split paragraph into runs, then chars. Measure with draw.textlength per char using font.

Alignment: left/center/right.

Colors: from pptx run.font.color.rgb.

Shapes: autoshape rectangles; fill.fore_color.rgb, line.color.rgb, line.width. Skip images (none).

Also shape may have text frame with text. draw.

Let's write.

My preview renderer is broken: child shape absolute positions. In pptxgenjs, child text boxes inside shapes get absolute coordinates (x: child absX which includes parent x). But my renderer draws them relative? Actually python-pptx gives absolute positions for child shapes if they are separate shapes. Wait in the generated XML, `card.addText` children are added as separate shapes at absolute coords? In the template, node children absX = parent absX + opts.x. So should be absolute. But the preview shows all text stacked at top. That suggests shape.left/top for child text is relative? Let me inspect: maybe the text boxes are group shapes? No.

Actually the issue: my `draw_shape` draws text after rectangle. But all text at top-left overlapping suggests x,y were 0? Hmm, the download bar text appears at top-left (y≈15px) instead of y=4.48in (645px). And cards' texts also top. That means `sh.top` for those text shapes is small/zero, i.e., they're child shapes with relative positions? Wait pptxgenjs "addText" as child: in template, flatten gets called with node children where child absX computed. But in my script I used `card.addText` — yes node system computes absX = parent.absX + opts.x. So should be absolute.

Unless pptxgenjs's shape.addText isn't the node system; the node system's `addShape` returns a node and its .addText works on node. Yes.

Let me inspect the pptx XML positions. Use python-pptx print shapes.

Aha — child text shapes have coordinates relative to parent, not absolute! The template's node system computes absX, but when `n.addText` uses opts with x/y then flatten sets x=absX... Wait flatten(c,s) uses c.absX which was px + (o.x||0) where px = n.absX. Hmm, but here x=0.22 not 0.77. So pptxgenjs itself nests child shapes? Actually pptxgenjs `addText` on a shape (pptx.Shape) adds text inside the shape's text frame, not a new shape. The template overrides addText? Let's look at the template again: node has addText push children. flatten adds them as separate shapes with abs coords. But our script uses `card = pres.addShape(...)` which returns a plain PptxGenJS shape, not the custom node! Because the custom node system is defined in template, but I wrote my own script without it. `pres.addShape` returns a Shape object whose `addText` writes into the shape's text frame. But then why separate shapes in XML? Because pptxgenjs Shape.addText adds text to the shape itself. Yet python-pptx shows separate shapes at 0.22, 0.15 — that means they are embedded as child? No, python-pptx lists them as separate shapes because... hmm, pptxgenjs when you call addText on a shape creates a separate text box shape in the slide with x,y relative? Actually PptxGenJS's `Shape.addText` (addTextToShape) appends a separate `<p:sp>` inside a group? No.

Wait python-pptx iterate shapes includes group shapes' children? No, only top-level unless grouped. These coordinates 0.22 look suspiciously relative to card. PptxGenJS's Shape.addText uses `this._slide.addText(text, {x: this.x + x, ...})`? Not sure. But the result: child text shapes have x=0.22 relative, meaning pptxgenjs treats the child x/y as offsets from slide origin? Actually PptxGenJS's shape.addText with `x:0.22` likely uses x relative to shape? The XML shows x=0.22 absolute, which means it used the provided x directly, not offset by parent. That's a bug in my script — in the template's node system, offsets are explicitly added. In plain PptxGenJS, `shape.addText` likely expects x/y relative to the shape? Hmm, but XML says absolute 0.22.

Actually PptxGenJS docs: `slide.addShape(...)` returns object; `shape.addText(text, options)` — options x/y are relative to shape? Typically examples do `shape.addText('...', { x: 0.1, y: 0.1, w: 1, h: 0.5 })` and it places relative. But here python-pptx reports 0.22/0.15, which if relative would render correctly in PowerPoint because the XML may nest? No, python-pptx sees top-level shapes; if nested in a group, it would be group shape. PptxGenJS might not support nesting and treats x/y as absolute, hence this known behavior: text positions must be absolute.

But wait, the template's custom node system exists exactly to handle absolute positioning by adding parent offsets. That confirms PptxGenJS addText on shape treats x/y as absolute slide coords. So my script needs absolute coords: card title x = cardX + 0.22, y = cardY + 0.15. And download bar children similarly, and accent bar needs offset.

Fix script accordingly: compute absolute positions when adding child text; or simpler, add text directly to slide at absolute coords. I'll adjust card child coordinates by adding x/y, and bar children by adding bar x/y, and the accent bar inside bar (currently x=0,y=0 -> top-left). Actually template uses `bar(lane,0,0,...)` with node system offsetting. In my script I need absolute.

Let me fix.

- Card accent? none.
- card num: x + 0.22, y + 0.15
- title: x + 0.78, y + 0.15
- desc: x + 0.22, y + 0.53
- bar accent: x=M, y=4.48
- bar label: x=M+0.28, y=4.48
- url: x=M+1.25, y=4.48
- "开源免费": x=M+7.95, y=4.48

Also preview renderer then will work (absolute).

Wait, does PptxGenJS's shape.addText actually add top-level? Yes.

Let me edit.

Wait: `card.addText` with x/y absolute? Does PptxGenJS addText on shape treat x/y relative or absolute? Evidence from XML shows x=0.22 absolute. But maybe that's because addText created a new shape and treated x as absolute. So yes.

But the accent bar added via bar.addShape with x=M: earlier I added x=0 which placed at 0. Now M. But does `shape.addShape` nested? PptxGenJS shape doesn't have addShape method! Wait, `bar` is the return of `s.addShape(...)` from pptxgenjs — is there `bar.addShape`? PptxGenJS's Shape class may not have addShape. It ran successfully, so maybe it does (returns new shape on slide). Fine.

However, the accent bar inside bar: earlier XML showed 0,0 0.07x0.55 — top-left. Now M. Good.

Also note `rect()` helper returns shape; card.addShape exists? It didn't error, and the accent in bar exists. Fine.

Regenerate and preview.

The preview looks good. Some issues:
- Card 01 desc wraps to 2 lines (telnet / ssh). Fits within card. Fine.
- Card 02 desc fits one line? It appears one line, tiny.
- Gap between title and cards is generous; page balances. Could improve visual hierarchy: the top half is empty-ish between subtitle (y1.52) and cards (2.02) - only 0.5in gap. Looks okay.
- The download bar is at bottom; fine.
- The accent bar at left of title spans eyebrow+title (0.55 to 1.7); visible only next to eyebrow/title? In preview it's visible from 0.55 to 1.7; subtitle at 1.52 inside. Fine.

Potential concern: card 02 desc at 9.5pt in a 4.29in card: text length 44 chars * ~0.09in = 4.0in, fits. Good.

But design feels a bit sparse in cards - desc only one line for 02/03/04, card height 1.02 leaves whitespace at bottom. Card 01 has 2 lines. Could enlarge desc to 10.5 and card height 1.0 still okay? With 2 lines at 10.5, desc h 0.4 might clip. Let's compute: 10.5pt line height ~0.19in, 2 lines 0.38 fits 0.4 but tight; in PowerPoint shrink handles. The skill says body inside cards 9-10.5. 9.5 is fine. The whitespace is acceptable given "one card one message".

Maybe improve: add right-side "01" watermark? no.

However the top-right page index "1 / 1" is good.

One issue: the title "oneTools" in ACC and rest TXT is good.

Check that download bar URL may overflow: 13pt * 57 chars ≈ 0.09*57=5.1in, within 6.6. Preview shows it ends at ~810/1024 (7.9in) from x1.8in -> 6.1in. Fine, "开源·免费" at 7.95, no overlap.

Now maybe include subtitle mention "V1.0.0" already.

Now validation after regeneration. Also markitdown.

All good. But let me double check actual PPT rendering with fonts: In PowerPoint, `Noto Serif SC` may not be recognized by that family name? Windows installed "NotoSerifSC-VF.ttf" likely family "Noto Serif SC". Fine. Fallback if not installed elsewhere: PowerPoint on other machines may not have Noto; but the deck is for user's machine. The skill allows fallback; could use "微软雅黑" for guaranteed. But Noto is installed here. Keep.

One concern: PptxGenJS uses shape.addText with text as separate top-level shapes, which is fine. But the text boxes I positioned absolute now. However, card.addText might still place them relative? Evidence from python-pptx after regeneration? Let me check coords now: should be 0.77, 2.17 etc. Quick verify.

已按你的要求生成 **1 页 16:9** 的 oneTools 介绍 PPT。

内容结构：
- 标题：oneTools 调试工具 V1.0.0
- 四张能力卡：ADB 调试、串口调试、网口调试、小工具与日志
- 底部下载地址：`https://github.com/knowledge24h/share/tree/main/oneTools`

已完成布局校验，0 个越界或空白问题。

[下载 oneTools调试工具介绍.pptx](computer:///c:/Users/liqih/Desktop/out/oneTools/oneTools调试工具介绍.pptx)

---

