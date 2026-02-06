# Smart Motion Detection: Pearson Correlation & Speed Factor

This repository documents a signal processing approach for dual-element PIR (Passive Infrared) motion sensors. Instead of simple threshold triggering, this method uses statistical correlation and signal slew rate (speed) to distinguish true human motion from false alarms like cloud shadows, wind noise, or ambient temperature shifts.

## 1. Core Theory: Pearson Correlation

The core of this detection method is the **Pearson Correlation Coefficient ($r$)**. By analyzing two signal channels from a PIR sensor (or two separate sensors), we can determine if the signals are related, how strongly they are related, and in what direction.

### The Formula

We use the "Raw Score" formula, which is efficient for 32-bit microcontrollers as it allows for single-pass calculation and O(1) sliding window updates.

$$
r = \frac{n(\sum XY) - (\sum X)(\sum Y)}{\sqrt{[n\sum X^2 - (\sum X)^2][n\sum Y^2 - (\sum Y)^2]}}
$$

Where:

* $n$: Window size (number of samples).
* $X, Y$: The raw ADC values from the two sensor channels.

### Interpretation of $r$

The coefficient $r$ outputs a value between **-1.0** and **+1.0**.

* **Strong Negative (-0.8 to -1.0):**
  * **Meaning:** "Push-Pull" effect. As signal A goes up, signal B goes down.
  * **Context:** This is the specific signature of an object moving **across** the field of view of a differential PIR sensor. This is our primary target for human motion.

* **Strong Positive (+0.8 to +1.0):**
  * **Meaning:** Common Mode signal. Both signals rise and fall together.
  * **Context:** Usually indicates global environmental changes, such as sunlight hitting the device, a cloud passing over the sun, or sudden ambient temperature shifts. These are typically false alarms.

* **Near Zero (~0.0):**
  * **Meaning:** Uncorrelated data.
  * **Context:** Electronic noise or wind causing random thermal fluctuations.

---

## 2. The Speed Factor (Slew Rate)

Correlation tells us the *shape* of the movement, but not the *speed*. To differentiate between a slow-moving cloud shadow and a person walking, we calculate a **Speed Factor**.

This is calculated as the **Average Absolute Derivative** (the average "jump" between consecutive samples) over the same window $n$.

### The Formula

$$
Speed = \frac{1}{n-1} \sum_{i=1}^{n-1} |x_i - x_{i-1}|
$$

### Interpretation

* **Low Speed (Sample $\Delta <$ Threshold):** Gradual changes. Examples: Cloud shadows, slow heating of the sensor housing.
* **High Speed (Sample $\Delta >$ Threshold):** Rapid changes. Examples: A person walking, running, or dropping an object.

---

## 3. The Classifier (Logic Table)

By combining the **Correlation ($r$)** and the **Speed Factor ($S$)**, we create a robust "Classifier" that filters out false positives with high accuracy.

| Scenario | Correlation ($r$) | Speed Factor ($S$) | Decision |
| :--- | :--- | :--- | :--- |
| **Person Walking** | **High Negative** <br>(-0.8 to -1.0) | **High** <br>(> Threshold) | ✅ **TRIGGER ALARM** <br>*(Valid Motion)* |
| **Cloud Shadow** | **High Positive or Negative** | **Low** <br>(< Threshold) | ❌ **IGNORE** <br>*(Environmental Drift)* |
| **Wind / Noise** | **Low / Random** <br>(~ -0.3 to +0.3) | **Medium/High** <br>(Jittery) | ❌ **IGNORE** <br>*(Uncorrelated Noise)* |
| **Global Light Shift** | **High Positive** <br>(+0.8 to +1.0) | **Any** | ❌ **IGNORE** <br>*(Common Mode Noise)* |
| **Car Headlights** | **High Positive** <br>(+0.9) | **Very High** | ❌ **IGNORE** <br>*(Fast Common Mode)* |
