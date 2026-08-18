package com.tomoree.gzapp;

import android.content.Intent;
import android.net.Uri;

import androidx.core.content.FileProvider;

import java.io.File;

public final class AndroidShareBridge {
    private AndroidShareBridge() {}

    public static boolean shareImage(String path, String chooserTitle) {
        GzActivity activity = GzActivity.currentActivity();
        if (activity == null || path == null || path.isEmpty()) return false;
        File image = new File(path);
        if (!image.isFile()) return false;
        try {
            Uri uri = FileProvider.getUriForFile(
                    activity, activity.getPackageName() + ".qtprovider", image);
            Intent send = new Intent(Intent.ACTION_SEND);
            send.setType("image/png");
            send.putExtra(Intent.EXTRA_STREAM, uri);
            send.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
            activity.runOnUiThread(() -> activity.startActivity(
                    Intent.createChooser(send, chooserTitle)));
            return true;
        } catch (RuntimeException exception) {
            return false;
        }
    }
}
