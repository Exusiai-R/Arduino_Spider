from maix import camera, display, image, nn, app, time, touchscreen

detector = nn.HandLandmarks(model="/root/models/hand_landmarks.mud")
# detector = nn.HandLandmarks(model="/root/models/hand_landmarks_bf16.mud")
landmarks_rel = False

cam = camera.Camera(320, 224, detector.input_format())
disp = display.Display()

ts = touchscreen.TouchScreen()

# Loading screen
img = cam.read()
img.draw_string(100, 112, "Loading...\nwait up to 10s", color = image.COLOR_GREEN)
disp.show(img)


# Train LinearSVC
import numpy as np

from LinearSVC import LinearSVC, LinearSVCManager

from contextlib import contextmanager
@contextmanager
def timer(name):
    import time
    result = {'passed': 0.}  # 使用字典存储结果
    start = time.time()
    yield result
    end = time.time()
    passed = end - start
    result['passed'] = passed
    print(f"{name} 耗时: {passed:.6f} 秒")

print("hello")
name_classes = ("one", "five", "fist", "ok", "heartSingle", "yearh", "three", "four", "six", "Iloveyou", "gun", "thumbUp", "nine", "pink","fuck")
last_train_time = 0

npzfile = np.load("trainSets.npz")
X_train = npzfile["X"]
y_train = npzfile["y"]
assert(len(X_train) == len(y_train))
print(f"X_train_len: {len(X_train)}")

# print(f"X_train: {X_train[0]}")
# print(f"y_train: {y_train[0]}")

import os

model_path = "/root/clf_dump.npz"

# --- 智能加载逻辑开始 ---
if os.path.exists(model_path):
    print("检测到已保存的模型，正在快速加载 (跳过90s训练)...")
    
    # 1. 直接从文件恢复“大脑”
    loaded_clf = LinearSVC.load(model_path)
    
    # 2. 初始化管理器，告诉它“已经训练过了 (pretrained=True)”
    # 注意：我们仍然传入 X_train 和 y_train，是为了后续如果你要录新动作，它还能继续学习
    clfm = LinearSVCManager(loaded_clf, X_train, y_train, pretrained=True)
    
    print("模型加载完成！")

else:
    print("未找到模型文件，开始首次完全训练 (约需90秒)...")
    
    with timer("Full Training") as r:
        # 1. 创建全新的大脑并开始训练
        new_clf = LinearSVC() 
        clfm = LinearSVCManager(new_clf, X_train, y_train) # 默认 pretrained=False，会自动开始训练
        
        last_train_time = r['passed']
        
        # 2. 训练完立刻保存到设备内部存储！
        # 这样下次开机就能直接读取了，实现了“录入摄像头模块”的效果
        print("训练完成，正在保存模型...")
        clfm.clf.save(model_path)
        print("模型已永久保存到设备中！")
# --- 智能加载逻辑结束 ---

print(f"Current Classes: {clfm.clf.classes}")

with timer("回归"):
    labels, confs = clfm.test(clfm.samples[0])
    recall_count = len(clfm.samples[1])
    right_count = np.sum(labels == clfm.samples[1])
    print(f"right/all= {right_count}/{recall_count}, acc: {right_count/recall_count}")
# clfm.clf.save("maix_clf_dump.npz")

print(type(clfm.clf))
# clf1 = LinearSVC.load("clf_dump.npz")
# print(f"{clfm.clf._W-clf1._W}, {clfm.clf._B-clf1._B}")

def preprocess(hand_landmarks, is_left=False, boundary=(1,1,1)):
    hand_landmarks = np.array(hand_landmarks).reshape((21, -1))
    vector = hand_landmarks[:,:2]
    vector = vector[1:] - vector[0]
    vector = vector.astype('float64') / boundary[:vector.shape[1]]
    if not is_left: # mirror
        vector[:,0] *= -1
    return vector




# main loop
class_nums_changing = False
while not app.need_exit():
    img = cam.read()
    # 检测手
    objs = detector.detect(img, conf_th=0.5, iou_th=0.45)
    
    if objs:
        obj = objs[0] # 获取第一只手
        
        # --- 1. 数据预处理 (提取特征) ---
        # 获取关键点
        hand_landmarks = obj.points[8:8+21*3]
        
        # 归一化处理 (保持和你采集时一样的逻辑)
        if landmarks_rel:
            x, y, w, h = obj.x, obj.y, obj.w, obj.h
            boundary = (w, h, 1)
        else:
            boundary = (img.width(), img.height(), 1)
            
        hand_landmarks = np.array(hand_landmarks).reshape((21, -1))
        vector = hand_landmarks[:,:2]
        vector = vector[1:] - vector[0]
        vector = vector.astype('float64') / boundary[:vector.shape[1]]
        feature = vector.flatten()
        
        if obj.class_id == 0: # 右手处理
            vector[:,0] *= -1
            
       # --- 2. 核心识别 (使用大脑判断) ---
        # 关键修改：把 feature 用 [] 包起来，变成 [feature]
        # 这样它就变成了 (1, 40) 的二维数组，解决 AxisError 报错
        res = clfm.test([feature])
        
        # res[0] 是类别数组，res[1] 是置信度数组
        # 因为我们只传了一个样本，所以取第 0 个结果
        class_id = int(res[0][0])
        prob = res[1][0]
        
        # 获取名字
        if class_id < len(name_classes):
            gesture_name = name_classes[class_id]
        else:
            gesture_name = "Unknown"
            
        msg = f"{gesture_name}: {prob:.2f}"
        
        # --- 3. 绘制结果 ---
        detector.draw_hand(img, obj.class_id, obj.points, 4, 10, box=True)
        # 2. 单独画出文字标签（在手的上方显示）
        # obj.x 和 obj.y 是手的左上角坐标，我们在它上面一点的位置画字
        img.draw_string(obj.x, obj.y - 20, msg, color=image.COLOR_GREEN, scale=1.5)
    # 显示图像
    disp.show(img)