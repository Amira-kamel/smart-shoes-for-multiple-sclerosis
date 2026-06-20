# from fastapi import FastAPI, File, UploadFile, Form
# from fastapi.responses import JSONResponse
# from fastapi.staticfiles import StaticFiles
# from fastapi.middleware.cors import CORSMiddleware
# import uvicorn
# import numpy as np
# from PIL import Image
# import time
# import tensorflow as tf
# import traceback

# # ---------------- Global variable to store last model result ----------------
# last_model_prediction = {"prediction": "unknown", "confidence": 0.0}

# # ---------------- Load TFLite Model ----------------
# try:
#     interpreter = tf.lite.Interpreter(
#         model_path=r"D:\grad_proj\Software\Software\Deploy_MobileNetV2\backend\stairs_model.tflite"
#     )
#     interpreter.allocate_tensors()
#     input_details = interpreter.get_input_details()
#     output_details = interpreter.get_output_details()
#     print("✅ TFLite Model loaded successfully")
# except Exception as e:
#     print(f"❌ Error loading TFLite model: {e}")
#     interpreter = None

# # ---------------- Initialize FastAPI ----------------
# app = FastAPI(title="Stairs Detection API")

# # ---------------- CORS Middleware ----------------
# app.add_middleware(
#     CORSMiddleware,
#     allow_origins=["*"],
#     allow_credentials=True,
#     allow_methods=["*"],
#     allow_headers=["*"],
# )

# app.mount("/static", StaticFiles(directory="."), name="static")


# # ---------------- Helper Functions ----------------
# def preprocess_image(img: Image.Image):
#     img = img.resize((48, 48))
#     img_array = np.array(img, dtype=np.uint8)
#     if img_array.ndim == 2:
#         img_array = np.stack([img_array] * 3, axis=-1)
#     img_array = np.expand_dims(img_array, axis=0)
#     return img_array


# def convert_rgb565_to_rgb(image_data, width, height):
#     arr = np.frombuffer(image_data, dtype=np.uint8).reshape((height, width, 2))
#     r = ((arr[:, :, 1] & 0xF8) >> 3).astype(np.uint8) * 8
#     g = (((arr[:, :, 1] & 0x07) << 3) | ((arr[:, :, 0] & 0xE0) >> 5)).astype(
#         np.uint8
#     ) * 4
#     b = (arr[:, :, 0] & 0x1F).astype(np.uint8) * 8
#     rgb = np.stack([r, g, b], axis=2)
#     return Image.fromarray(rgb, "RGB")


# # ---------------- Routes ----------------
# @app.get("/")
# async def root():
#     return {
#         "message": "🚀 Stairs Detection API",
#         "model_loaded": interpreter is not None,
#         "last_prediction": last_model_prediction,
#     }


# @app.post("/predict-binary")
# async def predict_binary(
#     image_data: UploadFile = File(...), width: int = Form(...), height: int = Form(...)
# ):
#     global last_model_prediction

#     if interpreter is None:
#         return JSONResponse({"error": "Model not loaded"}, status_code=500)

#     try:
#         contents = await image_data.read()
#         img = convert_rgb565_to_rgb(contents, width, height)
#         img_array = preprocess_image(img)

#         interpreter.set_tensor(input_details[0]["index"], img_array)
#         interpreter.invoke()
#         pred = interpreter.get_tensor(output_details[0]["index"])[0][0]

#         pred_int = int(pred)
#         if pred_int > 127:
#             predicted_label = "stairs"
#             confidence = (pred_int - 127) / 128 * 100
#         else:
#             predicted_label = "normal"
#             confidence = (127 - pred_int) / 128 * 100

#         confidence = round(confidence, 2)

#         # ✅ store last model result
#         last_model_prediction["prediction"] = predicted_label
#         last_model_prediction["confidence"] = confidence

#         print(f"[MODEL] {predicted_label} | {confidence}%")

#         return JSONResponse({"prediction": predicted_label, "confidence": confidence})

#     except Exception as e:
#         traceback.print_exc()
#         return JSONResponse({"error": str(e)}, status_code=500)


# @app.get("/get-detection")
# async def get_detection(distance: float):
#     print(f"[DISTANCE] {distance} cm  ---> sending last model prediction")

#     return JSONResponse(
#         {
#             "prediction": last_model_prediction["prediction"],
#             "confidence": last_model_prediction["confidence"],
#             "distance": distance,
#         }
#     )


# # ---------------- Run App ----------------
# if __name__ == "__main__":
#     print("🚀 Starting Stairs Detection API Server")
#     uvicorn.run(app, host="0.0.0.0", port=8000, reload=True)

# # #######################################################################


from fastapi import FastAPI, File, UploadFile, Form
from fastapi.responses import JSONResponse
from fastapi.staticfiles import StaticFiles
from fastapi.middleware.cors import CORSMiddleware

import uvicorn
import numpy as np
from PIL import Image
import tensorflow as tf
import traceback
import time
import threading


# =========================================================
# Global variable to store last model result
# =========================================================

last_model_prediction = {
    "prediction": "unknown",
    "confidence": 0.0
}


# =========================================================
# Load TFLite Model
# =========================================================

try:

    interpreter = tf.lite.Interpreter(
        model_path=r"D:\grad_proj\Software\Software\Deploy_MobileNetV2\backend\stairs_model.tflite"
    )

    interpreter.allocate_tensors()

    input_details = interpreter.get_input_details()
    output_details = interpreter.get_output_details()

    print("✅ TFLite Model loaded successfully")

except Exception as e:

    print(f"❌ Error loading model: {e}")

    interpreter = None


# =========================================================
# Initialize FastAPI
# =========================================================

app = FastAPI(title="Stairs Detection API")

app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_credentials=True,
    allow_methods=["*"],
    allow_headers=["*"],
)

app.mount("/static", StaticFiles(directory="."), name="static")


# =========================================================
# Background printer thread
# =========================================================

def background_printer():

    while True:

        print(
            f"[AUTO PRINT] Prediction: {last_model_prediction['prediction']} | "
            f"Confidence: {last_model_prediction['confidence']}%"
        )

        time.sleep(5)


# =========================================================
# Helper Functions
# =========================================================

def preprocess_image(img: Image.Image):

    img = img.resize((48, 48))

    img_array = np.array(img, dtype=np.uint8)

    if img_array.ndim == 2:
        img_array = np.stack([img_array] * 3, axis=-1)

    img_array = np.expand_dims(img_array, axis=0)

    return img_array


def convert_rgb565_to_rgb(image_data, width, height):

    arr = np.frombuffer(image_data, dtype=np.uint8)

    arr = arr.reshape((height, width, 2))

    r = ((arr[:, :, 1] & 0xF8) >> 3).astype(np.uint8) * 8

    g = (
        ((arr[:, :, 1] & 0x07) << 3)
        | ((arr[:, :, 0] & 0xE0) >> 5)
    ).astype(np.uint8) * 4

    b = (arr[:, :, 0] & 0x1F).astype(np.uint8) * 8

    rgb = np.stack([r, g, b], axis=2)

    return Image.fromarray(rgb, "RGB")


# =========================================================
# Routes
# =========================================================

@app.get("/")
async def root():

    return {

        "message": "Stairs Detection API Running",

        "model_loaded": interpreter is not None,

        "last_prediction": last_model_prediction

    }


# =========================================================
# Prediction endpoint
# =========================================================

# @app.post("/predict-binary")
# async def predict_binary(

#     image_data: UploadFile = File(...),

#     width: int = Form(...),

#     height: int = Form(...)

# ):

#     global last_model_prediction

#     if interpreter is None:

#         return JSONResponse(

#             {"error": "Model not loaded"},

#             status_code=500

#         )

#     try:

#         contents = await image_data.read()

#         img = convert_rgb565_to_rgb(contents, width, height)

#         img_array = preprocess_image(img)

#         interpreter.set_tensor(
#             input_details[0]["index"],
#             img_array
#         )

#         interpreter.invoke()

#         pred = interpreter.get_tensor(
#             output_details[0]["index"]
#         )[0][0]


#         pred_int = int(pred)

#         if pred_int > 127:

#             predicted_label = "stairs"

#             confidence = (pred_int - 127) / 128 * 100

#         else:

#             predicted_label = "normal"

#             confidence = (127 - pred_int) / 128 * 100


#         confidence = round(confidence, 2)


#         # store result
#         last_model_prediction["prediction"] = predicted_label

#         last_model_prediction["confidence"] = confidence


#         print(
#             f"[MODEL RESULT] {predicted_label} | {confidence}%"
#         )


#         return JSONResponse(

#             {
#                 "prediction": predicted_label,
#                 "confidence": confidence
#             }

#         )


#     except Exception as e:

#         traceback.print_exc()

#         return JSONResponse(

#             {"error": str(e)},

#             status_code=500

#         )

####### modified app.post ######## 
@app.post("/predict-binary")
async def predict_binary(
    image_data: UploadFile = File(...),
    width: int = Form(...),
    height: int = Form(...)
):
    global last_model_prediction

    if interpreter is None:
        return JSONResponse({"error": "Model not loaded"}, status_code=500)

    try:
        contents = await image_data.read()

        # ================= CONVERT IMAGE =================
        img = convert_rgb565_to_rgb(contents, width, height)
        img = img.resize((48, 48))

        img_array = np.array(img, dtype=np.float32)
        img_array = np.expand_dims(img_array, axis=0)

        # ================= HANDLE INPUT =================
        input_index = input_details[0]['index']
        input_dtype = input_details[0]['dtype']

        if input_dtype == np.uint8:
            img_array = img_array.astype(np.uint8)

        elif input_dtype == np.int8:
            scale, zero_point = input_details[0]['quantization']
            img_array = img_array / scale + zero_point
            img_array = img_array.astype(np.int8)

        else:
            img_array = img_array / 255.0

        # ================= INFERENCE =================
        interpreter.set_tensor(input_index, img_array)
        interpreter.invoke()

        output = interpreter.get_tensor(
            output_details[0]['index']
        )[0][0]

        # ================= DEQUANTIZE OUTPUT =================
        output_dtype = output_details[0]['dtype']
        if output_dtype == np.int8 or output_dtype == np.uint8:
            scale, zero_point = output_details[0]['quantization']
            output = (output - zero_point) * scale

        # ❗ IMPORTANT: DO NOT APPLY SIGMOID AGAIN
        p_stairs = float(output)
        p_normal = 1 - p_stairs

        predicted_label = "stairs" if p_stairs > 0.5 else "normal"
        confidence = max(p_stairs, p_normal) * 100
        confidence = round(confidence, 2)

        # ================= STORE RESULT =================
        last_model_prediction["prediction"] = predicted_label
        last_model_prediction["confidence"] = confidence

        print(f"[MODEL RESULT] {predicted_label} | {confidence}%")

        return JSONResponse({
            "prediction": predicted_label,
            "confidence": confidence
        })

    except Exception as e:
        traceback.print_exc()
        return JSONResponse({"error": str(e)}, status_code=500)

# =========================================================
# Get last detection
# =========================================================

@app.get("/get-detection")
async def get_detection(distance: float):

    print(
        f"[DISTANCE] {distance} cm | "
        f"Prediction: {last_model_prediction['prediction']} | "
        f"Confidence: {last_model_prediction['confidence']}%"
    )

    return JSONResponse(

        {
            "prediction": last_model_prediction["prediction"],
            "confidence": last_model_prediction["confidence"],
            "distance": distance,
        }

    )


# =========================================================
# Run Server
# =========================================================

if __name__ == "__main__":

    print("Starting Stairs Detection Server...")

    # start background printer
    printer_thread = threading.Thread(
        target=background_printer,
        daemon=True
    )

    printer_thread.start()

    uvicorn.run(

        app,

        host="0.0.0.0",

        port=8000,

        reload=True

    )

