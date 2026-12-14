import face_recognition
import cv2
import numpy as np
import os
import pyttsx3
import time
import threading  # <-- 1. IMPORT THREADING

# --- CONFIGURATION ---
KNOWN_FACES_DIR = 'known_faces'
TOLERANCE = 0.55
MODEL = 'hog'
WEBCAM_ID = 0
# ---------------------

# --- 2. REMOVED the old tts_engine = pyttsx3.init() ---
# We will initialize it inside the thread for safety.

# --- 3. GLOBAL VARIABLE to track speech thread ---
speech_thread_active = False
# -----------------------------------------------

def _speak_in_thread(text_to_speak):
    """
    Internal function that runs in a separate thread.
    It initializes its own TTS engine, speaks, and terminates.
    This PREVENTS the main loop from blocking.
    """
    global speech_thread_active
    try:
        # Initialize engine *inside* the thread
        tts_engine = pyttsx3.init()
        tts_engine.say(text_to_speak)
        tts_engine.runAndWait()
    except Exception as e:
        print(f"[TTS Thread Error]: {e}")
    finally:
        # Signal that this thread is done
        speech_thread_active = False

def speak(text):
    """
    Starts a new thread to speak the text, but only if 
    no other speech thread is currently running.
    """
    global speech_thread_active
    
    if not speech_thread_active:
        # Set the flag *before* starting the thread
        speech_thread_active = True
        print(f"[Speaking]: {text}") # This now means "Dispatching speech"
        
        # Create and start the non-blocking thread
        t = threading.Thread(target=_speak_in_thread, args=(text,))
        t.daemon = True # This allows the main program to exit
        t.start()
    else:
        # This will be printed if the loop tries to speak while 
        # the previous greeting is still in progress.
        print(f"[TTS Busy]: Skipping '{text}'")

def load_known_faces(faces_dir):
    """Loads face encodings and names from the known_faces directory."""
    print("Loading known faces...")
    known_face_encodings = []
    known_face_names = []

    if not os.path.exists(faces_dir):
        print(f"Error: Directory not found: {faces_dir}")
        print("Please create it and add images of known people.")
        return [], []

    for filename in os.listdir(faces_dir):
        if filename.lower().endswith(('.png', '.jpg', '.jpeg')):
            name = os.path.splitext(filename)[0]
            name = name.replace('_', ' ').title()
            image_path = os.path.join(faces_dir, filename)
            image = face_recognition.load_image_file(image_path)
            encodings = face_recognition.face_encodings(image)
            
            if len(encodings) > 0:
                known_face_encodings.append(encodings[0])
                known_face_names.append(name)
                print(f"Loaded encoding for {name}")
            else:
                print(f"Warning: No face found in {filename}. Skipping.")
    
    print(f"Loaded {len(known_face_names)} known faces.")
    return known_face_encodings, known_face_names

def main():
    known_faces_encodings, known_faces_names = load_known_faces(KNOWN_FACES_DIR)

    if not known_faces_names:
        print("No known faces loaded. Exiting.")
        return

    video_capture = cv2.VideoCapture(WEBCAM_ID)
    if not video_capture.isOpened():
        print(f"Error: Could not open webcam with ID {WEBCAM_ID}.")
        return

    print("Starting webcam feed. Press 'q' to quit.")

    last_seen_name = None
    last_greet_time = 0
    greet_cooldown = 10  # Seconds before greeting the same person again

    while True:
        ret, frame = video_capture.read()
        if not ret:
            print("Error: Failed to grab frame from webcam.")
            break

        small_frame = cv2.resize(frame, (0, 0), fx=0.25, fy=0.25)
        rgb_small_frame = cv2.cvtColor(small_frame, cv2.COLOR_BGR2RGB)

        face_locations = face_recognition.face_locations(rgb_small_frame, model=MODEL)
        face_encodings = face_recognition.face_encodings(rgb_small_frame, face_locations)

        current_name = "Unknown"

        for face_encoding, face_location in zip(face_encodings, face_locations):
            matches = face_recognition.compare_faces(known_faces_encodings, face_encoding, tolerance=TOLERANCE)
            name = "Unknown"
            face_distances = face_recognition.face_distance(known_faces_encodings, face_encoding)
            best_match_index = np.argmin(face_distances)
            
            if matches[best_match_index]:
                name = known_faces_names[best_match_index]

            current_name = name

            top, right, bottom, left = face_location
            top *= 4
            right *= 4
            bottom *= 4
            left *= 4

            cv2.rectangle(frame, (left, top), (right, bottom), (0, 0, 255), 2)
            cv2.rectangle(frame, (left, bottom - 35), (right, bottom), (0, 0, 255), cv2.FILLED)
            font = cv2.FONT_HERSHEY_DUPLEX
            cv2.putText(frame, name, (left + 6, bottom - 6), font, 1.0, (255, 255, 255), 1)

        # --- Trigger Actions (Speech) ---
        # This logic now works correctly because the loop doesn't block!
        current_time = time.time()

        if current_name != "Unknown":
            if current_name != last_seen_name or (current_time - last_greet_time) > greet_cooldown:
                # 1. Speak (now non-blocking)
                speak(f"Hello!, {current_name}. Nice to meet you!")
                
                # 2. Update tracking variables
                last_seen_name = current_name
                last_greet_time = current_time
        
        elif last_seen_name is not None and (current_time - last_greet_time) > greet_cooldown:
            print("System reset. Ready to greet again.")
            last_seen_name = None

        cv2.imshow('Video', frame)

        if cv2.waitKey(1) & 0xFF == ord('q'):
            break

    video_capture.release()
    cv2.destroyAllWindows()

if __name__ == "__main__":
    main()