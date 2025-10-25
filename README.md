# 🏠 SMART HOME — Arduino + Tinkercad

Este proyecto presenta una **casa inteligente (Smart Home)** diseñada y simulada en **Tinkercad**, controlada con un **Arduino UNO**.  
Integra diferentes sistemas automáticos: seguridad por sensor ultrasónico, lectura de temperatura, apertura de cochera por servo, alarmas visuales y sonoras, iluminación regulable y un display LCD para monitoreo del estado general.

---

## 🧠 Descripción del proyecto

La Smart Home está pensada como una maqueta funcional que combina **automatización y control desde comandos seriales o Bluetooth**.  
El sistema incluye:

- **Seguridad por sensor ultrasónico (HC-SR04):** detecta movimiento o presencia a una distancia configurable y activa alarma sonora y visual.  
- **Pantalla LCD I²C (16x2):** muestra mensajes del sistema, como temperatura, estado de seguridad o comandos ejecutados.  
- **Medición de temperatura (sensor TMP36):** visualizada en el LCD de forma manual o automática cada ciertos segundos.  
- **Cochera automatizada (servo motor):** se abre o cierra mediante comandos o detección de eventos.  
- **Luces RGB y luz blanca:** regulables por porcentaje de brillo.  
- **Sistema de alarma:** LED rojo y buzzer se activan ante detección de intrusos, con control por histéresis para evitar falsos disparos.  
- **LED azul indicador:** encendido cuando el garaje está abierto.  
- **LED verde de estado:** indica que el sistema está desbloqueado (UNLOCK).

---

## ⚙️ Componentes utilizados

- 1 × Arduino UNO  
- 1 × **Sensor ultrasónico HC-SR04**  
- 1 × **Sensor de temperatura TMP36**  
- 1 × **Pantalla LCD I²C 16x2 (dirección 0x27)**  
- 1 × **Servo motor SG90** (puerta del garaje)  
- 1 × **Buzzer** (alarma sonora)  
- 1 × **LED rojo** (alarma visual)  
- 1 × **LED verde** (estado desbloqueado)  
- 1 × **LED azul** (indicador de garaje abierto)  
- 1 × **LED RGB o tira multicolor** (iluminación ambiente)  
- 1 × **LED blanco regulable** (luz principal)  
- Resistencias (220 Ω o 330 Ω según LEDs)  
- Protoboard y cables de conexión  
- (Opcional) 1 × **Módulo Bluetooth HC-05**  

---

## 🧩 Archivos del proyecto

- `sketch.ino` → Código principal del sistema  
- `/images/schema.png` → Imagen del circuito simulado  
- `README.md` → Documentación del proyecto  

---

## 📸 Circuito en Tinkercad

![Circuito en Tinkercad](images/schema.png)

---

## 🚀 Cómo probar el proyecto

1. Descarga este repositorio.  
2. Abre el archivo `sketch.ino` en el **Arduino IDE**.  
3. Conecta tu **Arduino UNO** según el diagrama del circuito.  
4. Asegúrate de que los componentes estén en los pines indicados:  

   **Sensores y actuadores**
   - HC-SR04 → `TRIG=7`, `ECHO=8`  
   - TMP36 → `A0`  
   - Servo garaje → `D9`  
   - Buzzer → `D2`  
   - LCD I²C → `SDA=A4`, `SCL=A5`  

   **Luces**
   - LED rojo (alarma) → `D4`  
   - LED verde (estado) → `D12`  
   - LED azul (garaje) → `D3`  
   - LED RGB (multicolor) → `D5`  
   - Luz blanca regulable → `D6`  

5. Abre el **Monitor Serial (9600 bps)** o empareja un **módulo Bluetooth HC-05**.  
6. Envía los siguientes **comandos** para interactuar:

   **Seguridad**
   - `SEC:LOCK` → Activa la seguridad.  
   - `SEC:UNLOCK` → Desactiva la seguridad.  
   - `SEC:RANGE:<distancia>` → Cambia el umbral de detección (cm).  

   **Luces**
   - `LIGHTS:BRIGHT:<0–100%>` → Brillo de la luz RGB.  
   - `WHITE:BRIGHT:<0–100%>` → Brillo de la luz blanca.  

   **Cochera**
   - `GARAGE:OPEN` → Abre el garaje.  
   - `GARAGE:CLOSE` → Cierra el garaje.  
   - `GARAGE:POS:<0–180>` → Fija el ángulo manualmente.  
   - `GARAGE:STATUS` → Muestra estado actual.  

   **Temperatura**
   - `TEMP:READ` → Lee una vez la temperatura.  
   - `TEMP:AUTO:ON:<segundos>` → Muestra temperatura automáticamente.  
   - `TEMP:AUTO:OFF` → Desactiva el modo automático.  

---

## 🎥 Redes sociales

Sigue el desarrollo y las demostraciones de este y otros proyectos:

- 📱 **TikTok:** [code.in.mins](https://www.tiktok.com/@code.in.mins)  
- ▶️ **YouTube:** [code-in-mins](https://youtube.com/@code-in-mins)

---

## 🧾 Licencia

Este proyecto está disponible bajo la licencia **MIT**.  
Puedes usarlo, modificarlo y compartirlo con fines educativos o personales, citando al autor.

---

## 👨‍💻 Autor

Proyecto desarrollado por **Code in mins**  
> Experimentos, simulaciones y prototipos para aprender electrónica y robótica de forma práctica.