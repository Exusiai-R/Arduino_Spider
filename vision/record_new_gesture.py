from maix import camera, display, image, nn, app, time, touchscreen
import numpy as np

# --- 1. 基础设置 ---
detector = nn.HandLandmarks(model="/root/models/hand_landmarks.mud")
cam = camera.Camera(320, 224, detector.input_format())
disp = display.Display()
ts = touchscreen.TouchScreen()

# 复制 main.py 中的预处理函数，确保数据格式一致
def preprocess(hand_landmarks, is_left=False, boundary=(1,1,1)):
    hand_landmarks = np.array(hand_landmarks).reshape((21, -1))
    vector = hand_landmarks[:,:2]
    vector = vector[1:] - vector[0]
    vector = vector.astype('float64') / boundary[:vector.shape[1]]
    if not is_left: 
        vector[:,0] *= -1
    return vector


# --- 2. 加载旧数据 ---
print("Loading existing data...")
try:
    npzfile = np.load("trainSets.npz")
    X_all = npzfile["X"]
    y_all = npzfile["y"]
    print(f"Old data loaded. Samples: {len(y_all)}")
except:
    print("No trainSets.npz found! Starting fresh.")
    X_all = np.empty((0, 40)) # 假设40个特征
    y_all = np.empty((0,))

# --- 3. 采集循环 ---
NEW_CLASS_ID = 14  # 你的第15个分类，ID从0开始算，所以是14
SAMPLES_TO_COLLECT = 10 # 采集50张就够了
collected_count = 0
new_features_list = []

while not app.need_exit() and collected_count < SAMPLES_TO_COLLECT:
    img = cam.read()
    objs = detector.detect(img, conf_th=0.7, iou_th=0.45)
    
    msg = f"Target ID: {NEW_CLASS_ID}\nCollected: {collected_count}/{SAMPLES_TO_COLLECT}\nTap screen to record!"
    
    # 检测到手才允许录入
    valid_hand = False
    if objs:
        obj = objs[0] # 只取第一只手
        detector.draw_hand(img, obj.class_id, obj.points, 4, 10, box=True)
        
        # 预处理数据
        hand_landmarks = preprocess(obj.points[8:8+21*3], obj.class_id == 0, (img.width(), img.height(), 1))
        current_feature = hand_landmarks.flatten()
        valid_hand = True

    # 触摸检测
    x, y, pressed = ts.read()
    if pressed and valid_hand:
        # 录入一帧
        new_features_list.append(current_feature)
        collected_count += 1
        img.draw_circle(20, 20, 10, color=image.COLOR_GREEN, thickness=-1) # 录入指示灯
        print(f"Recorded frame {collected_count}")
        time.sleep_ms(50) #稍微延时避免重复太快

    img.draw_string(10, 10, msg, color=image.COLOR_RED, scale=1.5)
    disp.show(img)


if len(new_features_list) > 0:
    X_new = np.array(new_features_list)
    # 这里的 NEW_CLASS_ID 必须是你想要新增的 ID（比如 14）
    y_new = np.full((len(new_features_list),), NEW_CLASS_ID)
    
    # 合并新旧数据
    X_final = np.vstack([X_all, X_new])
    y_final = np.concatenate([y_all, y_new])
    
    # 核心：必须写回文件！
    np.savez("trainSets.npz", X=X_final, y=y_final)
    print(f"Successfully saved {len(y_final)} samples to trainSets.npz")
else:
    print("No data recorded, file not updated.")