import cv2
import mediapipe as mp
import paho.mqtt.client as mqtt
import speech_recognition as sr
import threading

# MQTT setup
MQTT_BROKER = "broker.emqx.io"
MQTT_PORT = 1883
MQTT_TOPIC = "home/led"

client = mqtt.Client()
client.connect(MQTT_BROKER, MQTT_PORT, 60)

# Mediapipe setup for hand tracking
mp_hands = mp.solutions.hands
mp_drawing = mp.solutions.drawing_utils
hands = mp_hands.Hands(min_detection_confidence=0.7, min_tracking_confidence=0.7)

# ------------------- Voice Recognition -------------------
def voice_control():
    recognizer = sr.Recognizer()
    mic = sr.Microphone()
    while True:
        try:
            with mic as source:
                print("Listening for voice commands...")
                recognizer.adjust_for_ambient_noise(source)
                audio = recognizer.listen(source)

            command = recognizer.recognize_google(audio).lower()
            print("Voice command:", command)

            if "motor on" in command:
                client.publish(MQTT_TOPIC, "1")
                print("Published: 1 (Motor ON)")

            elif "motor off" in command:
                client.publish(MQTT_TOPIC, "2")
                print("Published: 2 (Motor OFF)")

        except sr.UnknownValueError:
            pass
        except sr.RequestError as e:
            print("Could not request results; {0}".format(e))


# Run voice recognition in background thread
threading.Thread(target=voice_control, daemon=True).start()

# ------------------- Hand Gesture Detection -------------------
cap = cv2.VideoCapture(0)

def detect_fingers(hand_landmarks):
    finger_tips = [8, 12, 16, 20]  # index, middle, ring, pinky
    thumb_tip = 4
    fingers = []

    # Thumb
    if hand_landmarks.landmark[thumb_tip].x < hand_landmarks.landmark[thumb_tip - 2].x:
        fingers.append(1)
    else:
        fingers.append(0)

    # Other fingers
    for tip in finger_tips:
        if hand_landmarks.landmark[tip].y < hand_landmarks.landmark[tip - 2].y:
            fingers.append(1)
        else:
            fingers.append(0)

    return fingers

while cap.isOpened():
    success, image = cap.read()
    if not success:
        continue

    image = cv2.flip(image, 1)
    rgb_image = cv2.cvtColor(image, cv2.COLOR_BGR2RGB)
    results = hands.process(rgb_image)

    if results.multi_hand_landmarks:
        for hand_landmarks in results.multi_hand_landmarks:
            mp_drawing.draw_landmarks(image, hand_landmarks, mp_hands.HAND_CONNECTIONS)
            fingers = detect_fingers(hand_landmarks)

            # Check gestures
            if fingers[1] == 1 and fingers[2] == 0:  # Only Index finger
                client.publish(MQTT_TOPIC, "1")
                print("Published: 1 (Motor ON)")

            elif fingers[1] == 1 and fingers[2] == 1:  # Index + Middle finger
                client.publish(MQTT_TOPIC, "2")
                print("Published: 2 (Motor OFF)")

    cv2.imshow("Hand Gesture + Voice Control", image)
    if cv2.waitKey(1) & 0xFF == 27:  # ESC to exit
        break

cap.release()
cv2.destroyAllWindows()
