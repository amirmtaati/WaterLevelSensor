# Sensor calibration and measurement model

[Project overview](../README.md) · [Hardware](hardware.md) ·
[Calibration implementation](../firmware/src/calibration.cpp)

## 1. What the MPR121 measures

For ideal coaxial conductors with inner radius a, outer conductor inner
radius b, length L and dielectric permittivity ε, the capacitance is
approximately

```math
C_{phys}=\frac{2\pi\varepsilon L}{\ln(b/a)}
```

If the geometry and dielectric behavior are uniform, the immersed section
and dry section can be approximated as capacitors in parallel, giving
capacitance of the form C_phys(h) ≈ C_dry + k h. This is an idealized physical
model; insulation, conductivity, fringing, parasitic capacitance and the
electrical sensing circuit change the actual response.

The MPR121 charges its sensing electrode using a programmed current and
charge duration. Ideally, a constant charge Q = I·t produces V = Q/C_phys.
Its digitized, filtered measurement is therefore related to capacitance
but is not an absolute reading in farads. This project calls the filtered
ELE0 count **C** for historical consistency. More water means lower counts
in the measured calibration. Lower counts are not smaller physical
capacitance.

Firmware configures current and timing with these values (see
[config.hh](../firmware/include/config.hh) and
[sensor.cpp](../firmware/src/sensor.cpp)):

| Configuration | Value | Meaning |
| --- | --- | --- |
| Address | 0x5A | MPR121 I2C address |
| CONFIG1 | 0x14 | 20 µA charge current, first filter iterations = 6 |
| CONFIG2 | 0x62 | 2 µs charge time, second filter iterations = 4, electrode sample interval = 4 ms |
| ECR | 0x81 | ELE0 enabled |
| AUTOCONFIG0 | 0x00 | Automatic configuration disabled |

The electrode sampling interval is internal to the chip. The ESP32 reads
filtered counts every 20 ms (50 Hz target). It rejects count 0, count 1023
and out-of-range values indicating saturation or failed reads. It checks
important register values before every complete average. See the
[MPR121 datasheet](https://www.nxp.com/docs/en/data-sheet/MPR121.pdf) for
the register definitions. Changing charge current/time or probe geometry
changes the count-to-height relationship; recalibrate if either changes.

## 2. Reference observations

These are the reference measurements supplied during development; the
selected dry reference was updated to 607. The calibration range is
**0–20 cm**. They are not independent validation measurements.

| Height h (cm) | Filtered count C |
| ---: | ---: |
| 0 | 607.0 |
| 2.5 | 588.2 |
| 5 | 409.5 |
| 7.5 | 345.5 |
| 10 | 295.5 |
| 12.5 | 262.5 |
| 15 | 235.7 |
| 17.5 | 210.5 |
| 20 | 190.0 |

The older constant-flow experiments used a different count range and
reported plateaus near the end of filling; they are not merged with this
table because the acquisition conditions and actual time-to-height mapping
were not verified.

## 3. Two-constant linearization via pseudoinverse

Let x = 1/C and fit h ≈ a·x + b. The least-squares system is

```math
A=\begin{bmatrix}1/C_1&1\\1/C_2&1\\\vdots&\vdots\\1/C_n&1\end{bmatrix},
\quad \theta=\begin{bmatrix}a\\b\end{bmatrix},
\quad \hat{\theta}=A^+h.
```

The pseudoinverse minimizes the squared height residuals. With the nine
reference pairs above the fitted equation is

```text
h = 5294.14787 / C - 7.72595917   [cm]
```

The two constants are gain a = 5294.14787 (cm·count) and offset
b = −7.72595917 cm. This is affine in reciprocal count; it is **not**
linear in the original count C. Using only the five references at
0, 5, 10, 15 and 20 cm gives h = 5527.03352/C − 8.76912372.

The simple direct affine fit on all nine pairs is
h = −0.04141156·C + 24.46827839.

If exact reference endpoints are more important than least-squares residuals,
direct normalization is

```text
h = 20 * (607 - C) / (607 - 190)
```

and the reciprocal endpoint-constrained model is

```text
h = 20 * (1/C - 1/607) / (1/190 - 1/607)
  = 5531.41487 / C - 9.11270983
```

All of these equations are reference models, not the runtime mapping.

### MATLAB reproduction

```matlab
h = (0:2.5:20)';
C = [607; 588.2; 409.5; 345.5; 295.5; 262.5; 235.7; 210.5; 190];

A = [1 ./ C, ones(size(C))];
theta = pinv(A) * h;                      % [gain; offset]
hFit = A * theta;
e = hFit - h;
rmse = sqrt(mean(e.^2));
mae = mean(abs(e));
maxError = max(abs(e));
R2 = 1 - sum(e.^2) / sum((h - mean(h)).^2);

disp(theta)
fprintf('RMSE = %.3f cm | MAE = %.3f cm | Max = %.3f cm | R^2 = %.5f\n', ...
        rmse, mae, maxError, R2)

% Compare the direct fit and the reciprocal model.
D = [C, ones(size(C))];
direct = pinv(D) * h;
cPlot = linspace(min(C), max(C), 200)';
figure
plot(C, h, 'ko', cPlot, theta(1)./cPlot + theta(2), 'b-', ...
     cPlot, direct(1)*cPlot + direct(2), 'r--')
xlabel('Filtered ELE0 count'); ylabel('Height (cm)')
legend('Reference', 'Reciprocal fit', 'Direct affine fit', 'Location', 'best')
grid on
figure
stem(h, e)
xlabel('Reference height (cm)'); ylabel('Prediction error (cm)')
grid on
```

| Model (nine calibration pairs) | RMSE (cm) | R² |
| --- | ---: | ---: |
| Direct affine | 2.119 | 0.89220 |
| Reciprocal affine | 0.545 | 0.99286 |

R² ≈ 0.993 means approximately 99.3% of the variance in this calibration
dataset is explained by the reciprocal model. It is **not** a claim that the
sensor is 99.3% accurate.

## 4. Runtime height estimation

All constants and knots are in
[`calibration.hh`](../firmware/include/calibration.hh).
The two-constant method is included as `linearizedHeightCm(C)`, but the
live estimator calls `calibratedHeight(C, dryCounts)`, which uses
piecewise linear interpolation. For descending counts C_i and C_(i+1):

```math
h=h_i+(h_{i+1}-h_i)\frac{C_i-C}{C_i-C_{i+1}}.
```

The analytical `heightCm(C)` function reproduces each original reference
knot. The runtime `calibratedHeight(C, dryCounts)` preserves the original
5–20 cm interpolation and extrapolation below the 20 cm count. Extrapolated
values have no established accuracy; the 40 cm setting limit is not a
calibration limit.

### Empty after immersion (wet withdrawal)

A fully immersed probe, when withdrawn from the water, was measured at
**576 counts**, although the original 2.5 cm reference is 588.2 counts.
Residual water on or inside the probe is a plausible cause of this shift.
Because the two ranges overlap, a single count cannot reliably distinguish
a wet empty probe from shallow water.

The runtime estimator prioritizes a correct empty indication. It uses the
wet-empty reference (576), unless a valid startup dry mean is lower. The
existing 3-count deadband gives the default cutoff of 573.

```text
E = min(576, accepted startup mean)   // if no valid startup, E = 576
T = E - 3
h = 0                           if C >= T
h = 5 * (T - C) / (T - 409.5)    if 409.5 < C < T
h = original interpolation      if C <= 409.5
```

For the default cutoff, C = 576 and C = 588.2 both map to 0 cm; C = 409.5
still maps to 5 cm. The new shallow segment is monotonic and continuous;
it is an approximation, not a validated shallow-water calibration. The
original reciprocal fit and reference table remain unchanged. A shallow
critical-height threshold should not be relied on without independent
validation. If wet-empty readings later fall below the cutoff, collect
additional wet-empty data before changing it; an arbitrary wider deadband
would hide more real shallow water.

At startup, the first 50 valid readings are used to estimate dry counts.
The batch is accepted if its mean is 570–640 and its range (maximum minus
minimum) is at most 8 counts. If the check fails, the wet-empty reference
and original 5 cm-and-up mapping are still used. There is no late automatic
re-zero; the same conversion applies to both live and serial readings.

For responsiveness the live count is an exponential moving average:

```text
filtered = filtered + 0.2 * (newCount - filtered)
```

The serial output instead converts each independent batch mean of 50 valid
raw filtered ELE0 samples to height. During filling the live and serial
values need not agree because their windows differ and the mapping is
nonlinear. These filters reduce random jitter but cannot recover sensitivity
lost to saturation or systematic error.

## 5. Repeatable calibration protocol

1. Keep the probe, mounting, electrode wiring, MPR121 register values and
   water type unchanged for the full experiment.
2. Use a rigid ruler and a fixed reference plane to measure actual water
   height **with the probe installed**. Removing the rod changes displaced
   volume and may lower the water surface. Do not subtract a universal
   offset based on a single displacement example.
3. Start with a dry probe, let it settle and record repeated raw ELE0 count
   batches at each reference height. Wait for the water and electronics to
   settle before recording. Log both mean and standard deviation or spread.
4. Repeat ascending and descending measurements to check repeatability,
   hysteresis and residual wetting. Use finer spacing near empty, where
   counts may overlap.
5. Separate calibration runs from validation runs. Fit only the calibration
   set; assess the models using held-out measurements with a ruler as the
   reference. If validating above 20 cm, collect new calibrated reference
   points in that range before relying on estimates there.
6. Compare candidate models using MAE, RMSE, maximum absolute error and
   residual-versus-height plots on the validation data. Report repeatability
   and uncertainty separately. Avoid claiming accuracy from fit R² alone.

Current firmware prints **height**, not raw count arrays; the OLED ELE0 view
is useful for quick static checks. For a rigorous dataset, use a dedicated
calibration sketch with the identical register configuration, or deliberately
instrument the sensor module to log raw batch means. Restore normal firmware
afterward. No separate calibration acquisition program is currently included
in the repository.

A suggested measurement record (one row per repeated static batch):

```csv
run,direction,height_cm,mean_count,std_count,min_count,max_count,n,notes
```

If using a timed constant-flow fill, equal volume per second implies equal
height per second only if the effective cross-sectional area is constant
and the flow is stable. Record actual time when the target is reached,
including any plateau, and synchronize the samples with independently
measured height. Do not assume a nominal 72-second fill defines the true
height of every sample.

## 6. Updating the calibration

- Update the ordered reference table and spacing in
  [calibration.hh](../firmware/include/calibration.hh) together with the
  fitted constants and documentation. The current implementation assumes
  uniform height spacing and monotonically decreasing counts.
- Revisit dry limits, wet-empty reference, deadband and the shallow-segment
  logic if the probe or spacing changes; the current correction explicitly
  fixes index 2 at 5 cm. Record wet-empty repeats after full immersion and
  new shallow-water data separately before choosing a different cutoff.
- Run the regression tests and record independent bench results before
  trusting changed thresholds.

See [tests](../firmware/test/README.md) for the software and bench checklist.
