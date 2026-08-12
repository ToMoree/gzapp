package com.tomoree.gzapp;

import android.graphics.Bitmap;
import android.graphics.BitmapFactory;

import com.google.android.gms.tasks.Tasks;
import com.google.mlkit.vision.common.InputImage;
import com.google.mlkit.vision.text.Text;
import com.google.mlkit.vision.text.TextRecognition;
import com.google.mlkit.vision.text.TextRecognizer;
import com.google.mlkit.vision.text.chinese.ChineseTextRecognizerOptions;

import java.util.concurrent.TimeUnit;

public final class AndroidOcrBridge {
    private static final String ERROR_PREFIX = "__GZAPP_OCR_ERROR__:";

    private AndroidOcrBridge() {
    }

    public static String recognize(String imagePath) {
        Bitmap bitmap = BitmapFactory.decodeFile(imagePath);
        if (bitmap == null) {
            return ERROR_PREFIX + "无法读取裁剪后的图片";
        }

        TextRecognizer recognizer = TextRecognition.getClient(
                new ChineseTextRecognizerOptions.Builder().build());
        try {
            InputImage image = InputImage.fromBitmap(bitmap, 0);
            Text result = Tasks.await(recognizer.process(image), 30, TimeUnit.SECONDS);
            return result.getText();
        } catch (Exception exception) {
            return ERROR_PREFIX + "文字识别失败：" + exception.getClass().getSimpleName();
        } finally {
            recognizer.close();
            bitmap.recycle();
        }
    }
}
