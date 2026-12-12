package com.plum.se64;

import android.view.*;
import android.widget.*;
import android.util.Log;
import java.io.*;

/** Keep the SDL surface in focus at the window level. No second Activity or dialog window. */
final class Se64AimList implements Runnable {
    private final ViewGroup root;
    private Se64AimChannel channel;
    private LinearLayout panel;
    private ListView list;
    private View previous;
    private int shown;
    private boolean stopped, paused;

    Se64AimList(ViewGroup root, File run) {
        this.root = root;
        new Thread(() -> {
            try {
                Se64AimChannel connected = Se64AimChannel.connect(run);
                if (connected != null) root.post(() -> {
                    if (stopped) return;
                    channel = connected;
                    run();
                });
            } catch (IOException | RuntimeException e) {
                Log.w("SE64", "AIM list bridge unavailable", e);
            }
        }, "SE64-AIM").start();
    }

    boolean visible() { return panel != null; }

    void setPaused(boolean value) {
        paused = value;
        if (value && channel != null) {
            channel.cancel(channel.request());
            hide();
        }
    }

    public void run() {
        if (stopped) return;
        int request = channel.request();
        if (paused) channel.cancel(request);
        else if (request != shown) {
            if (request == 0) hide();
            else try {
                String[] rows = channel.rows(request);
                if (request == channel.request()) show(request, rows);
            } catch (IOException e) {
                channel.cancel(request);
                hide();
            }
        }
        if (!paused && visible() && panel.isShown()) channel.pulse(shown);
        root.postDelayed(this, 80);
    }

    private void show(int request, String[] rows) {
        hide();
        previous = root.findFocus();
        android.content.Context context = root.getContext();
        panel = new LinearLayout(context);
        panel.setOrientation(LinearLayout.VERTICAL);
        panel.setClickable(true);
        panel.setBackgroundColor(0xed111519);
        int pad = Math.round(16 * context.getResources().getDisplayMetrics().density);
        panel.setPadding(pad, pad, pad, pad);
        TextView title = new TextView(context);
        title.setTextColor(0xffede6ce);
        title.setTextSize(20);
        title.setText(Se64AimChannel.loading(request) ? R.string.aim_loading :
                rows.length == 0 ? R.string.aim_empty : R.string.aim_title);
        panel.addView(title);
        list = new ListView(context);
        list.setAdapter(new ArrayAdapter<String>(context, android.R.layout.simple_list_item_1, rows) {
            @Override public View getView(int i, View v, ViewGroup parent) {
                TextView t = (TextView)super.getView(i, v, parent);
                t.setTextColor(0xffffffff);
                return t;
            }
        });
        list.setSelector(new android.graphics.drawable.ColorDrawable(0xff52636e));
        list.setOnItemClickListener((p, v, i, id) -> channel.select(request, i));
        panel.addView(list, new LinearLayout.LayoutParams(-1, 0, 1));
        Button cancel = new Button(context);
        cancel.setText(android.R.string.cancel);
        cancel.setOnClickListener(v -> channel.cancel(request));
        panel.addView(cancel);
        shown = request;
        root.addView(panel, -1, -1);
        if (rows.length > 0) { list.requestFocusFromTouch(); list.setSelection(0); }
        else cancel.requestFocus();
        channel.ready(request);
    }

    // Android can deliver a controller D-pad as a joystick hat, key events, or both.
    private int hat;
    private long lastMove = -1;
    private boolean lastWasHat;

    private void move(int direction, long time, boolean fromHat) {
        if (list.getCount() == 0) return;
        if (lastMove >= 0 && fromHat != lastWasHat && Math.abs(time - lastMove) < 60) return;
        lastMove = time;
        lastWasHat = fromHat;
        int position = list.getSelectedItemPosition();
        list.requestFocusFromTouch();
        list.setSelection(Math.max(0, Math.min(list.getCount() - 1, position + direction)));
    }

    boolean motion(MotionEvent event) {
        if (event.getActionMasked() == MotionEvent.ACTION_MOVE &&
                event.isFromSource(InputDevice.SOURCE_JOYSTICK)) {
            for (int i = 0; i <= event.getHistorySize(); i++) {
                boolean current = i == event.getHistorySize();
                float y = current ? event.getAxisValue(MotionEvent.AXIS_HAT_Y)
                        : event.getHistoricalAxisValue(MotionEvent.AXIS_HAT_Y, i);
                int next = y > .5f ? 1 : y < -.5f ? -1 : 0;
                if (next != 0 && next != hat)
                    move(next, current ? event.getEventTime() : event.getHistoricalEventTime(i), true);
                hat = next;
            }
        }
        return true;
    }

    boolean key(KeyEvent e) {
        int k = e.getKeyCode();
        if (k == KeyEvent.KEYCODE_VOLUME_UP || k == KeyEvent.KEYCODE_VOLUME_DOWN) return false;
        if (e.getAction() == KeyEvent.ACTION_DOWN) {
            switch (k) {
                case KeyEvent.KEYCODE_BUTTON_B: case KeyEvent.KEYCODE_BACK: case KeyEvent.KEYCODE_ESCAPE:
                    channel.cancel(shown); break;
                case KeyEvent.KEYCODE_BUTTON_A: case KeyEvent.KEYCODE_ENTER: case KeyEvent.KEYCODE_DPAD_CENTER:
                    if (list.getCount() == 0) channel.cancel(shown);
                    else channel.select(shown, list.getSelectedItemPosition());
                    break;
                case KeyEvent.KEYCODE_DPAD_UP: case KeyEvent.KEYCODE_DPAD_DOWN:
                    move(k == KeyEvent.KEYCODE_DPAD_DOWN ? 1 : -1, e.getEventTime(), false);
                    break;
            }
        }
        return true;
    }

    private void hide() {
        if (panel != null) root.removeView(panel);
        panel = null;
        list = null;
        hat = 0;
        lastMove = -1;
        shown = 0;
        if (previous != null) previous.requestFocus();
        previous = null;
    }

    void stop() {
        stopped = true;
        root.removeCallbacks(this);
        if (shown != 0) channel.cancel(shown);
        hide();
    }
}
