package com.tomoree.gzapp;

import android.content.ClipData;
import android.content.Intent;
import android.net.Uri;
import android.util.Log;

import androidx.core.content.FileProvider;

import java.io.File;

public final class AndroidShareBridge {
    private static final String TAG = "GzAppShare";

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
            send.setClipData(ClipData.newRawUri("gzapp-pattern", uri));
            send.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
            Intent chooser = Intent.createChooser(send, chooserTitle);
            chooser.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
            activity.runOnUiThread(() -> {
                try {
                    activity.startActivity(chooser);
                } catch (RuntimeException exception) {
                    Log.e(TAG, "Cannot open Android share chooser", exception);
                }
            });
            return true;
        } catch (RuntimeException exception) {
            Log.e(TAG, "Cannot create a share URI for " + image, exception);
            return false;
        }
    }
}
