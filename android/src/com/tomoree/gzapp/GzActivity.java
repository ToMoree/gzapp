package com.tomoree.gzapp;

import android.app.Activity;
import android.content.Intent;
import android.net.Uri;
import android.os.Bundle;

import org.qtproject.qt.android.bindings.QtActivity;

import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;

public class GzActivity extends QtActivity {
    private static final int IMAGE_PICK_REQUEST = 4107;
    private static final int PATTERN_IMAGE_PICK_REQUEST = 4108;
    private static GzActivity currentActivity;

    public static GzActivity currentActivity() {
        return currentActivity;
    }

    private static native void nativeImageSelected(String path, String error);
    private static native void nativePatternImageSelected(String path, String error);

    @Override
    public void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        currentActivity = this;
    }

    @Override
    protected void onDestroy() {
        if (currentActivity == this) {
            currentActivity = null;
        }
        super.onDestroy();
    }

    public static boolean pickImage() {
        GzActivity activity = currentActivity;
        if (activity == null) {
            return false;
        }
        activity.runOnUiThread(() -> {
            Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
            intent.addCategory(Intent.CATEGORY_OPENABLE);
            intent.setType("image/*");
            activity.startActivityForResult(intent, IMAGE_PICK_REQUEST);
        });
        return true;
    }

    public static boolean pickPatternImage() {
        GzActivity activity = currentActivity;
        if (activity == null) return false;
        activity.runOnUiThread(() -> {
            Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
            intent.addCategory(Intent.CATEGORY_OPENABLE);
            intent.setType("image/*");
            activity.startActivityForResult(intent, PATTERN_IMAGE_PICK_REQUEST);
        });
        return true;
    }

    public static boolean backgroundApplication() {
        GzActivity activity = currentActivity;
        if (activity == null) return false;
        activity.runOnUiThread(() -> activity.moveTaskToBack(true));
        return true;
    }

    private static void notifyImageSelected(int requestCode, String path, String error) {
        if (requestCode == PATTERN_IMAGE_PICK_REQUEST) nativePatternImageSelected(path, error);
        else nativeImageSelected(path, error);
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        if (requestCode != IMAGE_PICK_REQUEST && requestCode != PATTERN_IMAGE_PICK_REQUEST) {
            super.onActivityResult(requestCode, resultCode, data);
            return;
        }
        if (resultCode != Activity.RESULT_OK || data == null || data.getData() == null) {
            notifyImageSelected(requestCode, "", "");
            return;
        }

        Uri uri = data.getData();
        try {
            File selected = File.createTempFile("gz_picker_", ".image", getCacheDir());
            try (InputStream input = getContentResolver().openInputStream(uri);
                 FileOutputStream output = new FileOutputStream(selected)) {
                if (input == null) {
                    notifyImageSelected(requestCode, "", "Cannot read the selected image");
                    return;
                }
                byte[] buffer = new byte[64 * 1024];
                int count;
                while ((count = input.read(buffer)) >= 0) {
                    output.write(buffer, 0, count);
                }
            }
            notifyImageSelected(requestCode, selected.getAbsolutePath(), "");
        } catch (Exception exception) {
            notifyImageSelected(requestCode, "", "Cannot import the selected image: "
                    + exception.getClass().getSimpleName());
        }
    }
}
