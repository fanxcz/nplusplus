package com.nplusplus.mobile;

import android.app.Activity;
import android.graphics.Color;
import android.os.Bundle;
import android.text.Editable;
import android.text.TextWatcher;
import android.view.Gravity;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import java.util.HashMap;
import java.util.Map;

public final class MainActivity extends Activity {
    private LinearLayout content;
    private TextView heading;
    private final Map<Long, TextView> appViews = new HashMap<>();
    private final Map<Long, Boolean> programmaticInputUpdates = new HashMap<>();
    private boolean nativeStarted = false;

    private static int dp(Activity activity, int value) {
        return Math.round(value * activity.getResources().getDisplayMetrics().density);
    }

    private native void nativeStart();
    private native void nativeClick(long id);
    private native void nativeTextChanged(long id, String value);
    private native void nativePause();
    private native void nativeResume();
    private native void nativeStop();

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);

        ScrollView scroll = new ScrollView(this);
        scroll.setFillViewport(true);
        content = new LinearLayout(this);
        content.setOrientation(LinearLayout.VERTICAL);
        content.setGravity(Gravity.TOP);
        content.setPadding(dp(this, 20), dp(this, 24), dp(this, 20), dp(this, 32));
        content.setBackgroundColor(Color.rgb(18, 24, 38));
        scroll.addView(content, new ScrollView.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));

        heading = new TextView(this);
        String appLabel = getApplicationInfo().loadLabel(getPackageManager()).toString();
        heading.setText(appLabel);
        setTitle(appLabel);
        heading.setTextSize(26);
        heading.setTextColor(Color.WHITE);
        content.addView(heading, new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));
        setContentView(scroll);

        System.loadLibrary("nppmobile");
        nativeStarted = true;
        nativeStart();
    }

    public void uiSetTitle(String value) {
        runOnUiThread(() -> {
            setTitle(value);
            heading.setText(value);
        });
    }

    public void uiSetBackground(long red, long green, long blue) {
        int r = (int) Math.max(0, Math.min(255, red));
        int g = (int) Math.max(0, Math.min(255, green));
        int b = (int) Math.max(0, Math.min(255, blue));
        runOnUiThread(() -> content.setBackgroundColor(Color.rgb(r, g, b)));
    }

    public void uiAddText(long id, String value) {
        runOnUiThread(() -> {
            TextView label = new TextView(this);
            label.setText(value);
            label.setTextSize(18);
            label.setTextColor(Color.WHITE);
            label.setPadding(0, dp(this, 10), 0, dp(this, 10));
            appViews.put(id, label);
            content.addView(label, new LinearLayout.LayoutParams(
                    ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));
        });
    }

    public void uiAddButton(long id, String value) {
        runOnUiThread(() -> {
            Button button = new Button(this);
            button.setText(value);
            appViews.put(id, button);
            LinearLayout.LayoutParams params = new LinearLayout.LayoutParams(
                    ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
            params.topMargin = dp(this, 8);
            params.bottomMargin = dp(this, 8);
            content.addView(button, params);
            button.setOnClickListener(view -> nativeClick(id));
        });
    }

    public void uiAddInput(long id, String hint) {
        runOnUiThread(() -> {
            EditText input = new EditText(this);
            input.setSingleLine(true);
            input.setHint(hint);
            input.setTextColor(Color.WHITE);
            input.setHintTextColor(Color.LTGRAY);
            appViews.put(id, input);
            LinearLayout.LayoutParams params = new LinearLayout.LayoutParams(
                    ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
            params.topMargin = dp(this, 8);
            params.bottomMargin = dp(this, 8);
            content.addView(input, params);
            input.addTextChangedListener(new TextWatcher() {
                @Override
                public void beforeTextChanged(CharSequence value, int start, int count, int after) {
                }

                @Override
                public void onTextChanged(CharSequence value, int start, int before, int count) {
                    if (!Boolean.TRUE.equals(programmaticInputUpdates.get(id))) {
                        nativeTextChanged(id, value.toString());
                    }
                }

                @Override
                public void afterTextChanged(Editable value) {
                }
            });
        });
    }

    public void uiSetText(long id, String value) {
        runOnUiThread(() -> {
            TextView view = appViews.get(id);
            if (view instanceof EditText) {
                programmaticInputUpdates.put(id, true);
                try {
                    view.setText(value);
                } finally {
                    programmaticInputUpdates.remove(id);
                }
            } else if (view != null) {
                view.setText(value);
            }
        });
    }

    @Override
    protected void onPause() {
        if (nativeStarted) {
            nativePause();
        }
        super.onPause();
    }

    @Override
    protected void onResume() {
        super.onResume();
        if (nativeStarted) {
            nativeResume();
        }
    }

    @Override
    protected void onDestroy() {
        if (nativeStarted) {
            nativeStop();
            nativeStarted = false;
        }
        super.onDestroy();
    }
}
