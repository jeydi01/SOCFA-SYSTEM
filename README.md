# SoCFA

**IoT-based Soil Condition and Field Analysis with Normalizing Difference Vegetation Index (NDVI) Determination using Convolutional Neural Network (CNN) Algorithm integrating Drone and Wireless Sensor Nodes via ESP32 Communication**

SoCFA is a low-cost monitoring system that helps rice (palay) farmers assess the condition of their fields. It combines aerial imaging from a drone with soil measurements from wireless sensor nodes, and presents one overall field condition (Healthy, Moderate or Poor) with recommendations on a simple web dashboard.

## How it works

- **Drone imaging.** A Raspberry Pi 5 mounted on a drone captures paired images with an RGB camera and a NoIR camera fitted with a blue filter.
- **Vegetation analysis.** NDVI is computed from the NoIR image, and a Convolutional Neural Network (CNN) classifies the RGB image. The two results are combined by late fusion into the drone result.
- **Soil monitoring.** ESP32-based sensor nodes measure soil pH, electrical conductivity, moisture and temperature, and send the readings over Wi-Fi. A Random Forest model classifies the soil condition.
- **Field assessment.** The drone and soil results are combined into the Overall Land and Crop Health Score (OLCHS), which gives the overall field condition.
- **Dashboard.** Farmers view the NDVI analysis, the soil condition and the field assessment, together with decision support explaining why each result was given and what to do.

## System components

| Component | Description |
|---|---|
| Drone image system | Raspberry Pi 5, Raspberry Pi RGB camera, Raspberry Pi NoIR camera with blue filter |
| Soil sensor nodes | ESP32 microcontroller, RS485 soil sensor (pH, EC, moisture, temperature), solar power |
| Analysis | NDVI, CNN (TensorFlow/Keras), Random Forest (scikit-learn), late fusion |
| Backend and database | Node.js (Express), Python (Flask), Firebase |
| Dashboard | Web interface: NDVI Analysis, Soil Condition and Field Assessment pages |

## Researchers

Almarez, Bolivar, Facundo
Bachelor of Science in Computer Engineering
Colegio de Muntinlupa
