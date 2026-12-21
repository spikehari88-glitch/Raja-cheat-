// kotlin | AimNative.kt | Android 8.0+ | target: JNI wrapper ke libaimcore.so
package com.ffwebagent

import android.graphics.Bitmap

object AimNative {

    init {
        System.loadLibrary("aimcore")
    }

    external fun initEngine(w: Int, h: Int)
    external fun initDetector(modelPath: String, inputSize: Int)
    external fun pickTarget(targets: IntArray, fov: Float, cx: Float, cy: Float): Int
    external fun computeDrag(tx: Float, ty: Float, smoothing: Float, cx: Float, cy: Float): FloatArray
    external fun detect(rgba: ByteArray, width: Int, height: Int): IntArray

    // helper: Bitmap → ByteArray RGBA8888
    fun bitmapToRgba(bmp: Bitmap): ByteArray {
        val w = bmp.width
        val h = bmp.height
        val pixels = IntArray(w * h)
        bmp.getPixels(pixels, 0, w, 0, 0, w, h)
        val out = ByteArray(w * h * 4)
        for (i in pixels.indices) {
            val p = pixels[i]
            out[i * 4 + 0] = ((p shr 16) and 0xFF).toByte() // R
            out[i * 4 + 1] = ((p shr 8) and 0xFF).toByte()  // G
            out[i * 4 + 2] = (p and 0xFF).toByte()          // B
            out[i * 4 + 3] = ((p ushr 24) and 0xFF).toByte() // A
        }
        return out
    }

    fun detectBitmap(bmp: Bitmap): List<AimEngine.Target> {
        val rgba = bitmapToRgba(bmp)
        val flat = detect(rgba, bmp.width, bmp.height)
        val out = mutableListOf<AimEngine.Target>()
        var i = 0
        while (i + 2 < flat.size) {
            out.add(AimEngine.Target(
                flat[i].toFloat(),
                flat[i + 1].toFloat(),
                flat[i + 2] / 1000.0f
            ))
            i += 3
        }
        return out
    }
}
