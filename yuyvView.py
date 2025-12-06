import cv2
import numpy as np

WIDTH = 640
HEIGHT = 480
FILENAME = 'raw_frame.yuyv'

def display_yuyv():
    try:
        with open(FILENAME, 'rb') as f:
            raw_data = f.read()
        yuv_matrix = np.frombuffer(raw_data, dtype=np.uint8)
        
        yuv_matrix = yuv_matrix.reshape((HEIGHT, WIDTH, 2))
        
        bgr_image = cv2.cvtColor(yuv_matrix, cv2.COLOR_YUV2BGR_YUYV)
        
        cv2.imwrite("captured_frame.png", bgr_image)
        print("Saved converted image to 'captured_frame.png'")

    except FileNotFoundError:
        print(f"Error: Could not find '{FILENAME}'.")
    except Exception as e:
        print(f"An error occurred: {e}")

if __name__ == "__main__":
    display_yuyv()