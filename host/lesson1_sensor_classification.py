"""第一课：用模拟 MPU6050 数据完成一个最小 AI 分类流程。"""

from __future__ import annotations

from dataclasses import dataclass

import numpy as np
from sklearn.metrics import accuracy_score, classification_report, confusion_matrix
from sklearn.model_selection import train_test_split
from sklearn.tree import DecisionTreeClassifier


AXES = ("ax", "ay", "az", "gx", "gy", "gz")
LABELS = ("static", "tilt_left", "tilt_right", "shake")
SAMPLE_RATE_HZ = 50
WINDOW_SIZE = 50  # 1 秒数据作为一个样本


@dataclass
class SensorWindow:
    """一段连续的六轴传感器数据。"""

    data: np.ndarray  # shape: [WINDOW_SIZE, 6]
    label: str


def generate_sensor_window(label: str, rng: np.random.Generator) -> SensorWindow:
    """生成一秒钟的模拟传感器数据。单位近似为 g 和 deg/s。"""

    if label not in LABELS:
        raise ValueError(f"未知动作: {label}")

    t = np.arange(WINDOW_SIZE, dtype=np.float32) / SAMPLE_RATE_HZ
    data = np.zeros((WINDOW_SIZE, len(AXES)), dtype=np.float32)

    # 加速度 z 轴约为 1g，模拟重力分量。
    data[:, 2] = 1.0

    if label == "tilt_left":
        data[:, 0] = -0.75
        data[:, 2] = 0.66
        data[:, 4] = -8.0
    elif label == "tilt_right":
        data[:, 0] = 0.75
        data[:, 2] = 0.66
        data[:, 4] = 8.0
    elif label == "shake":
        data[:, 0] = 0.45 * np.sin(2 * np.pi * 5 * t)
        data[:, 1] = 0.25 * np.sin(2 * np.pi * 7 * t)
        data[:, 3] = 90 * np.sin(2 * np.pi * 5 * t)
        data[:, 5] = 35 * np.sin(2 * np.pi * 7 * t)

    # 模拟传感器噪声。
    data += rng.normal(0.0, 0.035, size=data.shape).astype(np.float32)
    return SensorWindow(data=data, label=label)


def extract_features(window: np.ndarray) -> np.ndarray:
    """从一个时间窗口提取简单特征。"""

    mean = window.mean(axis=0)
    std = window.std(axis=0)
    rms = np.sqrt(np.mean(window * window, axis=0))
    return np.concatenate((mean, std, rms)).astype(np.float32)


def build_dataset(samples_per_label: int = 250) -> tuple[np.ndarray, np.ndarray]:
    rng = np.random.default_rng(20260730)
    features: list[np.ndarray] = []
    labels: list[str] = []

    for label in LABELS:
        for _ in range(samples_per_label):
            window = generate_sensor_window(label, rng)
            features.append(extract_features(window.data))
            labels.append(label)

    return np.vstack(features), np.array(labels)


def main() -> None:
    x, y = build_dataset()
    x_train, x_test, y_train, y_test = train_test_split(
        x, y, test_size=0.25, random_state=42, stratify=y
    )

    model = DecisionTreeClassifier(max_depth=5, random_state=42)
    model.fit(x_train, y_train)
    prediction = model.predict(x_test)

    print("=== 传感器动作分类 ===")
    print(f"样本数量: {len(y)}")
    print(f"每个样本: {WINDOW_SIZE} 点 × 6 轴 = 1 秒数据")
    print(f"特征数量: {x.shape[1]}（均值、标准差、RMS）")
    print(f"准确率: {accuracy_score(y_test, prediction):.2%}")
    print("\n分类报告:")
    print(classification_report(y_test, prediction, labels=LABELS, zero_division=0))
    print("混淆矩阵，行是真实类别，列是预测类别:")
    print("类别顺序:", ", ".join(LABELS))
    print(confusion_matrix(y_test, prediction, labels=LABELS))


if __name__ == "__main__":
    main()
