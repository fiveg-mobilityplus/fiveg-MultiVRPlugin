package com.multivr;

import java.util.Locale;

/**
 * 這台頭盔的 Camera2 參數 → mapper_S 讀的雙目標定（K1/D1/K2/D2/R/T，OpenCV YAML）。
 * 從 Unity 專案 Assets/Plugins/Android/Markerless/Camera2Calib.java 搬過來，公式相同
 * （markerless 專案 calib_check.camera2_calib）：
 * 50/51 是系統已去畸變的虛擬相機（D 全 0）；W×H 串流 = activeArray 置中裁成 W:H 再縮放；
 * LENS_POSE_ROTATION 是感測器→相機的四元數 (x,y,z,w)，LENS_POSE_TRANSLATION 是鏡頭中心（感測器座標）。
 * shortcut: 假設 App 沒設 SCALER_CROP_REGION（置中裁切）；改裁切或變焦要跟著改。
 */
final class Camera2Calib {
    private Camera2Calib() {}

    /** intr = (fx, fy, cx, cy, s)；aw/ah = activeArray 寬高 → 串流 W×H 的 3×3 內參（列優先）。 */
    static double[] intrinsics(int W, int H, float[] intr, int aw, int ah) {
        double s = Math.max((double) W / aw, (double) H / ah);
        return new double[]{
                intr[0] * s, 0, (intr[2] - (aw - W / s) / 2) * s,
                0, intr[1] * s, (intr[3] - (ah - H / s) / 2) * s,
                0, 0, 1};
    }

    static double[] quatToRot(float[] q) {
        double x = q[0], y = q[1], z = q[2], w = q[3];
        return new double[]{
                1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w),
                2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w),
                2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)};
    }

    /** R = Rr·Rlᵀ（左相機座標 → 右相機座標），T = Rr·(tl − tr)。 */
    static String yaml(int W, int H,
                       float[] intrL, float[] rotL, float[] transL, int awL, int ahL,
                       float[] intrR, float[] rotR, float[] transR, int awR, int ahR) {
        double[] k1 = intrinsics(W, H, intrL, awL, ahL), k2 = intrinsics(W, H, intrR, awR, ahR);
        double[] rl = quatToRot(rotL), rr = quatToRot(rotR);
        double[] r = new double[9], t = new double[3];
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                double v = 0;
                for (int k = 0; k < 3; k++) v += rr[i * 3 + k] * rl[j * 3 + k];
                r[i * 3 + j] = v;
            }
            double v = 0;
            for (int k = 0; k < 3; k++) v += rr[i * 3 + k] * (transL[k] - transR[k]);
            t[i] = v;
        }
        double[] d = new double[5];
        StringBuilder sb = new StringBuilder("%YAML:1.0\n---\n");
        sb.append("image_width: ").append(W).append('\n');
        sb.append("image_height: ").append(H).append('\n');
        mat(sb, "K1", 3, 3, k1); mat(sb, "D1", 1, 5, d);
        mat(sb, "K2", 3, 3, k2); mat(sb, "D2", 1, 5, d);
        mat(sb, "R", 3, 3, r); mat(sb, "T", 3, 1, t);
        return sb.toString();
    }

    private static void mat(StringBuilder sb, String name, int rows, int cols, double[] v) {
        sb.append(name).append(": !!opencv-matrix\n   rows: ").append(rows)
          .append("\n   cols: ").append(cols).append("\n   dt: d\n   data: [ ");
        for (int i = 0; i < v.length; i++) {
            if (i > 0) sb.append(", ");
            sb.append(String.format(Locale.US, "%.17g", v[i]));
        }
        sb.append(" ]\n");
    }
}
