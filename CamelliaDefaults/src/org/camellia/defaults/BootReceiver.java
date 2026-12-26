package org.camellia.defaults;

import android.content.BroadcastReceiver;
import android.content.ContentResolver;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.provider.Settings;
import android.util.Log;

/**
 * Applies device default Global settings exactly once on first boot after
 * install/wipe, leaving subsequent user choices untouched.
 */
public class BootReceiver extends BroadcastReceiver {
    private static final String TAG = "CamelliaDefaults";
    private static final String PREFS = "defaults_state";
    private static final String KEY_APPLIED = "applied_v2";
    private static final float DEFAULT_ANIM_SCALE = 0.5f;

    @Override
    public void onReceive(Context context, Intent intent) {
        if (!Intent.ACTION_BOOT_COMPLETED.equals(intent.getAction())) {
            return;
        }
        SharedPreferences prefs = context.getSharedPreferences(PREFS, Context.MODE_PRIVATE);
        if (prefs.getBoolean(KEY_APPLIED, false)) {
            return;
        }

        ContentResolver cr = context.getContentResolver();
        setAnimScaleIfDefault(cr, Settings.Global.WINDOW_ANIMATION_SCALE);
        setAnimScaleIfDefault(cr, Settings.Global.TRANSITION_ANIMATION_SCALE);
        setAnimScaleIfDefault(cr, Settings.Global.ANIMATOR_DURATION_SCALE);

        prefs.edit().putBoolean(KEY_APPLIED, true).apply();
    }

    private static void setAnimScaleIfDefault(ContentResolver cr, String key) {
        float cur = Settings.Global.getFloat(cr, key, -1.0f);
        if (cur < 0.0f || Math.abs(cur - 1.0f) < 0.001f || Math.abs(cur - 0.6f) < 0.001f) {
            Settings.Global.putFloat(cr, key, DEFAULT_ANIM_SCALE);
            Log.i(TAG, "Defaulted " + key + " to " + DEFAULT_ANIM_SCALE);
        }
    }
}
