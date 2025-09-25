import sys
import subprocess
from PyQt5.QtCore import Qt
from PyQt5.QtWidgets import (
    QApplication, QWidget, QPushButton,
    QVBoxLayout, QLineEdit, QLabel, QMessageBox
)
from PyQt5.QtGui import QWindow
from PyQt5.QtWidgets import QWidget as QtWidget


def find_window_id_by_name(name: str):
    """
    调用 wmctrl -l 来查找包含 name 的窗口 ID
    返回十进制整数 ID，没找到返回 None
    """
    try:
        output = subprocess.check_output(["wmctrl", "-l"], text=True)
    except FileNotFoundError:
        print("请先安装 wmctrl: sudo apt install wmctrl")
        return None

    for line in output.splitlines():
        parts = line.split(None, 3)
        if len(parts) < 4:
            continue
        win_id_hex = parts[0]  # 窗口 ID (十六进制)
        title = parts[3]
        if name.lower() in title.lower():
            return int(win_id_hex, 16)  # 转换为整数
    return None


class EmbedWindowApp(QWidget):
    def __init__(self):
        super().__init__()
        self.setWindowTitle("嵌入外部窗口示例")

        self.layout = QVBoxLayout(self)

        self.info_label = QLabel("请输入窗口标题关键字：")
        self.layout.addWidget(self.info_label)

        self.input_line = QLineEdit()
        self.layout.addWidget(self.input_line)

        self.btn = QPushButton("嵌入窗口")
        self.btn.clicked.connect(self.embed_window)
        self.layout.addWidget(self.btn)

        self.container = None

    def embed_window(self):
        name = self.input_line.text().strip()
        if not name:
            QMessageBox.warning(self, "错误", "请输入窗口名称关键字")
            return

        wid = find_window_id_by_name(name)
        if wid is None:
            QMessageBox.warning(self, "错误", f"未找到标题包含 “{name}” 的窗口")
            return

        # 创建 QWindow 包装并嵌入
        window = QWindow.fromWinId(wid)
        window.setFlags(Qt.WindowType.FramelessWindowHint)

        if self.container:
            self.layout.removeWidget(self.container)
            self.container.deleteLater()

        self.container = QtWidget.createWindowContainer(window)
        self.layout.addWidget(self.container)


if __name__ == "__main__":
    app = QApplication(sys.argv)
    w = EmbedWindowApp()
    w.resize(800, 600)
    w.show()
    sys.exit(app.exec())