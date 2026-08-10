# 智能驾驶视觉识别代码

- `vision_detection.py`：红绿灯检测、斑马线检测、摄像头采集与 `/detect` 发布。
- `nav_with_detection.py`：导航节点订阅 `/detect`，识别到 `red` 或 `white` 后停车 3 秒。
