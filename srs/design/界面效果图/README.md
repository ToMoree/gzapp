# gzapp 界面效果图 v0.2

本目录包含根据 `interaction_design_v0.2.md`、`interaction_decisions.md` 与现有 HTML 原型生成的移动端界面效果图。

- 基准画板：390 × 844 px，适用于 Android/iOS 共用视觉评审。
- 视觉方向：暖白底、草木绿强调色、随机底色与钩织纹理占位图。
- 图片规则：用户未上传示例图片时显示稳定随机色纹理；线色、钩针等可选数据未填写时隐藏对应标签。
- 主页规则：无“查看全部”，上次制作保持中等高度，新建图解与已暂停项目同屏可见。
- 制作页规则：当前步骤通过卡片边框、背景和文字层级高亮，不使用圆点；浏览位置通过独立细轨滑块表示。

- `preview.html`：可直接用浏览器打开的全部界面 HTML 总览，不依赖 PNG 文件。
- `views/00-all-screens-overview.png`：全部页面总览图。
- `views/01` 至 `views/24`：可以单独评审的界面与关键状态图。

如需重新导出，在本目录运行：

```powershell
node .\render-screens.cjs
```

生成脚本只更新本目录的 `preview.html` 和 `views/*.png`，不修改主工程代码。
