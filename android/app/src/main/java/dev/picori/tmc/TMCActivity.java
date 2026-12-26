package dev.picori.tmc;

import android.content.Context;
import android.content.pm.ActivityInfo;
import android.hardware.display.DisplayManager;
import android.os.Build;
import android.os.Bundle;
import android.view.Display;
import android.view.DisplayCutout;
import android.view.View;
import android.view.Window;
import android.view.WindowInsets;
import android.widget.RelativeLayout;
import org.libsdl.app.SDLActivity;

/**
 * Project Picori — The Minish Cap PC port, Android shell.
 *
 * The entire game (engine + PPU + audio + ImGui menus + touch overlay) lives
 * in libmain.so, built by xmake (repo root: `xmake f -p android ...`). SDL3 is
 * statically linked into it, so the only library to load is "main"; SDL's
 * Java-side glue binds to the JNI_OnLoad exported from the static SDL inside.
 */
public class TMCActivity extends SDLActivity {
    // Same set the second-screen panel uses (see SecondScreenPresentation) and
    // the same set SDL's own glue would apply — kept here so the game window
    // never depends on SDL having dispatched COMMAND_CHANGE_WINDOW_STYLE.
    private static final int IMMERSIVE_FLAGS =
            View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
            | View.SYSTEM_UI_FLAG_FULLSCREEN
            | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
            | View.SYSTEM_UI_FLAG_LAYOUT_STABLE
            | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
            | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION;

    /** How often the split layout asks native whether the panel should show. */
    private static final long PANEL_POLL_MS = 100;

    /** Null on a one-screen phone, where the panel lives in this window. */
    private SecondScreenManager mSecondScreen;

    // One-screen phones: portrait, with the game on top, the panel under it
    // and the touch controls at the bottom (port/port_handheld.h). Decided
    // once, before the window exists; a display plugged in later (a TV, a
    // cast) does not pull the panel off the phone.
    private boolean mSplit;
    private SecondScreenView mPanel;
    private boolean mBigPicture;
    private final Runnable mPanelPoll = new Runnable() {
        @Override
        public void run() {
            // The panel is stacked over the SDL surface, so it hides while
            // the ROM picker or the port menu needs the whole window.
            int want = nativePanelWanted() ? View.VISIBLE : View.INVISIBLE;
            if (mPanel.getVisibility() != want) {
                mPanel.setVisibility(want);
            }
            if (nativeBigPicture() != mBigPicture) {
                layoutSplit(mLayout.getWidth(), mLayout.getHeight());
            }
            mPanel.postDelayed(this, PANEL_POLL_MS);
        }
    };

    @Override
    protected String[] getLibraries() {
        return new String[] { "main" };
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        mSplit = isOneScreenPhone();
        if (mSplit) {
            setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_PORTRAIT);
        }
        super.onCreate(savedInstanceState);
        // SDL_WINDOW_FULLSCREEN at SDL_CreateWindow time (port/port_main.c) is
        // not enough on its own: SDL only pushes the immersive flags onto the
        // decor view from COMMAND_CHANGE_WINDOW_STYLE, and the window theme's
        // FLAG_FULLSCREEN alone leaves the status bar drawn solid over the top
        // of the game whenever there is notification state to show — which is
        // why the bar only went away with Do Not Disturb on (issue #4). Own the
        // system-bar state here instead, the way the second-screen panel and
        // the zelda3-android mod on the same hardware already do.
        applyImmersiveMode();
        if (mLayout == null) {
            return; // SDL could not load the game and is showing its own error
        }
        if (mSplit) {
            addSplitPanel();
        } else {
            mSecondScreen = new SecondScreenManager(this);
        }
    }

    /**
     * True when there is nowhere else to put the panel: the game is on the
     * main display, no second one is attached, and the device is held
     * upright by nature. A landscape-built handheld with a single screen
     * keeps the full-width picture it had.
     */
    private boolean isOneScreenPhone() {
        if (getWindowManager().getDefaultDisplay().getDisplayId() != Display.DEFAULT_DISPLAY) {
            return false;
        }
        DisplayManager dm = (DisplayManager) getSystemService(Context.DISPLAY_SERVICE);
        if (dm != null && dm.getDisplays(DisplayManager.DISPLAY_CATEGORY_PRESENTATION).length > 0) {
            return false;
        }
        android.graphics.Point size = new android.graphics.Point();
        Display display = getWindowManager().getDefaultDisplay();
        display.getRealSize(size);
        int rotation = display.getRotation();
        boolean sideways = rotation == android.view.Surface.ROTATION_90
                || rotation == android.view.Surface.ROTATION_270;
        return sideways ? size.x > size.y : size.y > size.x;
    }

    // SDL asks for "any orientation" once its window exists (it is created
    // resizable), which would undo the portrait lock above.
    @Override
    public void setOrientationBis(int w, int h, boolean resizable, String hint) {
        if (mSplit) {
            setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_PORTRAIT);
            return;
        }
        super.setOrientationBis(w, h, resizable, hint);
    }

    private void addSplitPanel() {
        mPanel = new SecondScreenView(this);
        mPanel.setZOrderMediaOverlay(true); // above SDL's own SurfaceView
        mPanel.setVisibility(View.INVISIBLE);
        mLayout.addView(mPanel, new RelativeLayout.LayoutParams(1, 1));
        mLayout.addOnLayoutChangeListener((v, l, t, r, b, ol, ot, or, ob) -> {
            if (r - l != or - ol || b - t != ob - ot) {
                // Posted: params set during a layout pass are ignored by it.
                v.post(() -> layoutSplit(v.getWidth(), v.getHeight()));
            }
        });
    }

    /** Share the window out between the game, the panel and the controls. */
    private void layoutSplit(int w, int h) {
        if (w <= 0 || h <= w) {
            nativeSetSplit(0, 0, 0, 0); // still turning to portrait
            return;
        }
        int top = cutoutTop();
        // 3:2 picture at full width, unless a squarish screen (a tablet, an
        // open foldable) would leave no room under it.
        int game = Math.min(w * 2 / 3, h * 38 / 100);
        int rest = h - top - game;
        int controls = Math.min(Math.max(rest * 44 / 100, w * 55 / 100), rest / 2);
        // The big picture is cropped to 4:3 during play; the panel pays for it.
        mBigPicture = nativeBigPicture();
        if (mBigPicture) {
            game = Math.max(game, Math.min(w * 3 / 4, h * 38 / 100));
            rest = h - top - game;
        }
        RelativeLayout.LayoutParams params = new RelativeLayout.LayoutParams(w, rest - controls);
        params.topMargin = top + game;
        mPanel.setLayoutParams(params);
        nativeSetSplit(top, game, h - controls, controls);
    }

    private int cutoutTop() {
        if (Build.VERSION.SDK_INT < 28) {
            return 0;
        }
        WindowInsets insets = getWindow().getDecorView().getRootWindowInsets();
        DisplayCutout cutout = insets != null ? insets.getDisplayCutout() : null;
        return cutout != null ? cutout.getSafeInsetTop() : 0;
    }

    private static native void nativeSetSplit(int gameTop, int gameH, int controlsTop, int controlsH);
    private static native boolean nativePanelWanted();
    private static native boolean nativeBigPicture();

    // The flags are dropped by the system every time the window loses focus
    // (notification shade, power menu, the panel's own display churn), and
    // nothing in SDL's glue puts them back. Re-assert on the way in.
    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) {
            applyImmersiveMode();
        }
    }

    private void applyImmersiveMode() {
        Window window = getWindow();
        if (window == null) {
            return;
        }
        window.getDecorView().setSystemUiVisibility(IMMERSIVE_FLAGS);
        // Arm SDL's own re-hide watchdog (SDLActivity.onSystemUiVisibilityChange
        // ignores bar reveals unless this is set). IMMERSIVE_STICKY already
        // auto-hides a swipe-revealed bar, but a bar the system raises on its
        // own — a notification arriving mid-game — produces no focus change for
        // the override above to catch, so the watchdog is what covers it. Safe
        // to force on: there is no windowed mode on Android (port_main.c).
        mFullscreenModeActive = true;
    }

    // The panel tracks onStart/onStop, not onResume/onPause. onPause also
    // fires for transient interruptions — permission dialogs, system popups,
    // display config changes — where tearing the Presentation down just makes
    // the bottom screen flash to the launcher and back (a zelda3-android
    // lesson from the same hardware). onStop is the real "user left the app"
    // boundary, and it is also SDL's own: this SDLActivity glue pauses the
    // native thread from onStop/onStart when mHasMultiWindow is set (API 24+,
    // i.e. every device we target), so the panel's Surface comes and goes in
    // step with the game that feeds it. Keeping the panel up past onStop
    // would leave the native painter (a free-running ~20 Hz thread, see
    // port/port_second_screen.c) redrawing a frozen game in the background.
    @Override
    protected void onStart() {
        super.onStart();
        if (mSecondScreen != null) {
            mSecondScreen.start();
        }
        if (mPanel != null) {
            mPanel.post(mPanelPoll);
        }
    }

    @Override
    protected void onStop() {
        if (mSecondScreen != null) {
            mSecondScreen.stop();
        }
        if (mPanel != null) {
            mPanel.removeCallbacks(mPanelPoll);
        }
        super.onStop();
    }
}
