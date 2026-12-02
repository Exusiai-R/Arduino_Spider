#!/usr/bin/env python3
from maix import nn, camera, display, image, app, touchscreen, uart, pinmap, err, time
import numpy as np
import os
from LinearSVC import LinearSVC, LinearSVCManager
from config import FACE_LABELS as Knownfaces

# --- 人脸识别配置 ---
detect_model = "/root/models/yolov8n_face.mud"
feature_model = "/root/models/insghtface_webface_r50.mud"
face_db_path = "/root/faces.bin"
'''
if os.path.exists(face_db_path):
    try:
        os.remove(face_db_path)
        print(f"成功删除: {face_db_path}")
    except OSError as e:
        print(f"删除失败: {e}")
else:
    print("文件不存在，无需删除")
'''
# --- 手势识别配置 ---
hand_model_path = "/root/models/hand_landmarks.mud"
svc_model_path = "/root/clf_dump.npz"
svc_data_path = "trainSets.npz"

# 手势类别 (顺序需与训练集一致)
hand_classes = ("one", "five", "fist", "ok", "heartSingle", "yearh", "three", 
                "four", "six", "Iloveyou", "gun", "thumbUp", "nine", "pink", "fuck")

print(">>> 正在初始化系统...")

# --- A. 初始化人脸识别 (保留你的逻辑) ---
rec = nn.FaceRecognizer(detect_model, feature_model, dual_buff=True)

if os.path.exists(face_db_path):
    rec.load_faces(face_db_path)
    next_id = len(rec.labels) + 1
else:
    next_id = 1 # 修正：空库时ID应从1开始，避免跳号
print(f"人脸系统就绪. 当前库中人数: {len(rec.labels)}")


# --- B. 初始化手势识别 (LinearSVC) ---
hand_detector = nn.HandLandmarks(model=hand_model_path)
clfm = None

if os.path.exists(svc_data_path):
    npzfile = np.load(svc_data_path)
    X_train = npzfile["X"]
    y_train = npzfile["y"]
    
    if os.path.exists(svc_model_path):
        print("加载已有手势模型...")
        loaded_clf = LinearSVC.load(svc_model_path)
        clfm = LinearSVCManager(loaded_clf, X_train, y_train, pretrained=True)
    else:
        print("未找到手势模型，开始训练...")
        new_clf = LinearSVC()
        clfm = LinearSVCManager(new_clf, X_train, y_train)
        new_clf.save(svc_model_path)
        print("手势模型训练完成并保存")
else:
    print("警告: 未找到 trainSets.npz，手势识别功能将不可用")

 #YOLO11初始化
yolo_detector = nn.YOLO11(model="/root/models/yolo11n.mud", dual_buff = True)

#串口收发初始化

pin_function = {
        "A16": "UART0_TX",
        "A17": "UART0_RX",
        "A19": "UART1_TX",
        "A18": "UART1_RX"
    }
for pin, func in pin_function.items():
    err.check_raise(pinmap.set_pin_function(pin, func), f"Failed set pin{pin} function to {func}")
Hiwonder = "/dev/ttyS0"
Voice = "/dev/ttyS1"

UART_Hiwonder = uart.UART(Hiwonder, 115200)
UART_Voice = uart.UART(Voice, 115200)



# 使用人脸模型的分辨率
cam = camera.Camera(rec.input_width(), rec.input_height(), rec.input_format())
disp = display.Display()
ts = touchscreen.TouchScreen()

last_key_state = False

print(">>> 系统启动完成")



while not app.need_exit():
    handfuck = False
    handfive = False
    # 1. 获取输入
    img = cam.read()
    points = ts.read() # 获取触摸状态
    if not img: continue
    # 三大核心功能定义
    face_list = []
    hand_list = []
    objects = []
    # 安全获取触摸状态 (防止 points 为空时访问下标报错)
    # 对应你代码中的 points[2] == 1
    is_pressed = False
    if points and len(points) > 2 and points[2] == 1:
        is_pressed = True
    is_pressed = False

    # 模块一：人脸识别
    faces = rec.recognize(img, 0.5, 0.45, 0.65, True)

    for face in faces:
        # 画人脸框
        color = image.COLOR_GREEN if face.class_id != 0 else image.COLOR_RED
        img.draw_rect(face.x, face.y, face.w, face.h, color, 2)

        if face.class_id != 0:
            # === 已知人脸 ===
            try:
                name = rec.labels[face.class_id]
                img.draw_string(face.x, face.y - 20, Knownfaces[face.class_id-1], image.COLOR_GREEN)
                face_list.append(Knownfaces[face.class_id-1])
            except:
                img.draw_string(face.x, face.y - 20, f"ErrID:{face.class_id}", image.COLOR_RED)
                pass
                
        
        else:
            # === 陌生人 / 录入逻辑 (你的代码) ===
            # 兼容性修正：v4中空列表为 []，不等于 ['unknown']，为了保证逻辑生效，这里做了兼容
            is_db_empty = (len(rec.labels) == 1) 
            
            # 你的核心判断逻辑：分数 > 0.2 或者 (空库 且 按下)
            if face.score > 0.2 or (is_db_empty and is_pressed):
                # print(face) # 调试用，可注释
                
                # 如果按下了屏幕，执行录入
                if is_pressed:
                    label = str(next_id)
                    rec.add_face(face, label)
                    rec.save_faces(face_db_path) # 立即保存
                    print(f"New face enrolled: ID {label}")
                    
                    last_key_state = True
                    next_id += 1
                    #img.draw_string(face.x, face.y - 20, f"Added:{label}", image.COLOR_BLUE)
                else:
                    # 没按屏幕但分数 > 0.2 (认为是潜在目标)
                    pass
                    #img.draw_string(face.x, face.y - 20, "Stranger (Press to Add)", image.COLOR_BLUE)
            else:
                # 低分且非强制录入
                msg = "Low Score" if face.score > 0 else "No DB Data"
                #img.draw_string(face.x, face.y - 20, f"{msg}:{round(face.score,3)}", image.COLOR_RED)
                last_key_state = False

    # 模块二：手势识别
    if clfm: # 确保模型已加载
        hands = hand_detector.detect(img, conf_th=0.5, iou_th=0.45)
        
        if hands:
            hand = hands[0] # 只处理第一只手
            
            # --- 特征提取 (保持与训练一致) ---
            landmarks = hand.points[8:8+21*3]
            data = np.array(landmarks).reshape((21, -1))
            
            # 计算相对坐标
            vector = data[:, :2]
            vector = vector[1:] - vector[0]
            
            # 归一化
            boundary = (img.width(), img.height())
            vector = vector.astype('float64') / boundary
            
            # 镜像处理 (右手翻转X轴)
            if hand.class_id == 0:
                vector[:, 0] *= -1
            
            feature = vector.flatten()
            
            # --- 预测 ---
            res = clfm.test([feature])
            class_id = int(res[0][0])
            prob = res[1][0]
            
            gesture_name = hand_classes[class_id] if class_id < len(hand_classes) else "Unknown"
            
            # --- 绘图 ---
            #hand_detector.draw_hand(img, hand.class_id, hand.points, 4, 10, box=True)
            hand_list.append(gesture_name)
            # 在手的位置下方显示手势名称，避免遮挡人脸文字
            #img.draw_string(hand.x, hand.y + hand.h + 5, f"Hand: {gesture_name}", image.COLOR_YELLOW, scale=1.5)
    # 模块三 物体识别
    objs = yolo_detector.detect(img, conf_th = 0.5, iou_th = 0.45)
    for obj in objs:
        #img.draw_rect(obj.x, obj.y, obj.w, obj.h, color = image.COLOR_RED)
        msg = f'{yolo_detector.labels[obj.class_id]}: {obj.score:.2f}'
        #img.draw_string(obj.x, obj.y, msg, color = image.COLOR_RED)
        objects.append(yolo_detector.labels[obj.class_id])
    #print(face_list)
    #print(hand_list)
    #print(objects)
    # 显示画面
    disp.show(img)
    if(len(face_list)!= 0):
        for i in face_list:
            objects.append("Master:"+i)
            try:
                objects.remove('person')
            except:
                pass
    if(len(hand_list)!= 0):
        for i in hand_list:
            objects.append("Hand gesture:"+i)
            if(i == 'fuck'):
                handfuck = True
            if(i == 'five'):
                handfive = True
    #串口发送
    data = UART_Voice.read(-1,0) 
    #UART_Hiwonder.write_str("TEST\n")
    
    # 判断是否读到了数据
    if data and len(data) > 0: 
        cmd = data.decode().strip()
        print(cmd)
        print(objects)
        
        if cmd == "QUERY_VISION":
            # 整理看到的物体名称
            if len(objects) == 0:
                response = "nothing"
            else:
                # 例如生成: "person, cup, keyboard"
                #names = [obj.label for obj in objs]
                response = ", ".join(objects)
            
            # 发送回 ESP32
            UART_Voice.write(f"VISION_RESULT:{response}\n".encode())
            UART_Hiwonder.write_str(cmd+'\n')
            time.sleep(1)
        else:
            UART_Hiwonder.write_str(cmd+'\n')
            time.sleep(1)
    #elif(handfive):
        #UART_Hiwonder.write_str('HELLO'+'\n')
        #time.sleep(1)
    #elif(handfuck):
        #UART_Hiwonder.write_str('ATTACK'+'\n')
        #time.sleep(1)