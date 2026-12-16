package org.openbw.androidtest;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Intent;
import android.graphics.Color;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.StateListDrawable;
import android.graphics.drawable.RippleDrawable;
import android.content.res.ColorStateList;
import android.hardware.input.InputManager;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.RadioButton;
import android.widget.RadioGroup;
import android.widget.ScrollView;
import android.widget.TextView;
import android.widget.Toast;
import java.io.BufferedReader;
import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.List;
import java.util.Collections;
import java.util.Locale;
import java.util.Set;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

/** Offline Android host with a native C++ game engine and Android rendering. */
public final class MainActivity extends Activity {
  private static final String[] MPQS = {"STARDAT.MPQ", "BROODAT.MPQ", "patch_rt.mpq"};
  private static final int PICK_DATA = 10, PICK_MAP = 11, PICK_REPLAY = 12, IMPORT_REPLAY = 13, PICK_HD2_SPRITES = 14, PICK_REMASTERED_FOLDER = 15, IMPORT_PROFILE151 = 16, EXPORT_PROFILE151 = 17;
  private static volatile boolean remasteredImportActive, remasteredCancelRequested;
  private NativeNearby nearbyPermissionRequest;
  private NativeNearby nearbyBluetoothRequest;
  void requestNearbyBluetooth(NativeNearby owner,boolean discoverable) {
    nearbyBluetoothRequest=owner;
    Intent intent=new Intent(discoverable?android.bluetooth.BluetoothAdapter.ACTION_REQUEST_DISCOVERABLE:android.bluetooth.BluetoothAdapter.ACTION_REQUEST_ENABLE);
    if(discoverable)intent.putExtra(android.bluetooth.BluetoothAdapter.EXTRA_DISCOVERABLE_DURATION,300);
    try{startActivityForResult(intent,discoverable?49:48);}catch(SecurityException e){nearbyBluetoothRequest=null;owner.bluetoothResult(discoverable,false);}
  }

  void requestNearbyPermissions(NativeNearby owner,String[] permissions) {
    nearbyPermissionRequest=owner;requestPermissions(permissions,47);
  }
  @Override public void onRequestPermissionsResult(int request,String[] permissions,int[] grants) {
    super.onRequestPermissionsResult(request,permissions,grants);
    if(request!=47)return;NativeNearby owner=nearbyPermissionRequest;nearbyPermissionRequest=null;
    // Nearby rechecks the full permission set, including grants held before
    // this request and the Approximate/Precise location choice.
    if(owner!=null)owner.permissions();
  }
  private byte[] pendingReplay;
  private NativeSurface pendingReplayView;
  private long pendingReplayRequest;
  private final ArrayDeque<String> logs = new ArrayDeque<String>();
  private final ExecutorService io = Executors.newSingleThreadExecutor();
  private FrameLayout root, launchHost199;
  private LaunchTitle199 launchTitle199;
  final LaunchMusic201 launchMusic201 = new LaunchMusic201();
  private boolean launchDataReady199, launchRouted199, restoreOptions199, skipLaunchTap199;
  private boolean launchTitleDrawn205;
  final LaunchTiming205 launchTiming205 = new LaunchTiming205(io,
      android.os.SystemClock::elapsedRealtimeNanos, line -> android.util.Log.i("StarDroidStartup", line));
  private volatile boolean launchClosed199;
  private static final Object launchDataLock199=new Object();
  private final ArrayDeque<Runnable> launchResults199=new ArrayDeque<>();
  private NativeSurface game;
  private volatile NativeSurface replayImportView;
  private boolean optionsVisible = true, activityResumed;
  private int optionsScrollY;
  private InputManager inputManager;
  private boolean inputDevicesRegistered;
  private final InputManager.InputDeviceListener inputDevices = new InputManager.InputDeviceListener() {
    @Override public void onInputDeviceAdded(int deviceId) {}
    @Override public void onInputDeviceChanged(int deviceId) {}
    @Override public void onInputDeviceRemoved(int deviceId) { resetPhysicalInput(); }
  };
  private volatile boolean importing;
  private String dataRecoveryIssue = "";
  private boolean importPromptShown160;
  private AlertDialog importPrompt160;
  private boolean pendingMapMultiplayer, pendingMapExpansion=true;
  private final Runnable mapImportRefresh = new Runnable() {
    @Override public void run() {
      if(isDestroyed()||!activityResumed)return;
      if(MapImportState.snapshot()!=null) {
        showMapImportMenu();
        root.postDelayed(this,250);
      }
    }
  };
  private GameDataOperation.Lease dataLease;
  private int languageCheck150;
  private boolean waitingForDataOperation, storageSuspendedGame;
  private final Runnable operationRefresh = new Runnable() {
    @Override public void run() {
      if(isDestroyed())return;
      if(GameDataOperation.busy()) {
        if(noticeView!=null)noticeView.setText(PortText.text(GameDataOperation.message()));
        root.postDelayed(this,500);
      } else if(waitingForDataOperation) {
        waitingForDataOperation=false;notice=GameDataOperation.message();
        recoverGameData();if(dataRecoveryIssue.isEmpty())refreshLanguage();showHome();
      }
    }
  };
  private final android.content.BroadcastReceiver storageReceiver = new android.content.BroadcastReceiver() {
    @Override public void onReceive(android.content.Context context, Intent intent) {
      if (!launchRouted199 || GameDataOperation.busy() || isDestroyed()) return;
      if (!GameDataStorage.available(MainActivity.this)) {
        showStorageUnavailable();
      } else if (optionsVisible) showHome();
    }
  };
  private int activeMission = 1;
  private TextView noticeView;
  private TextView patchVersionView118;
  private long patchVersionRequest118;
  private String notice = "";
  private UpdateUi198 releaseUpdates;

  @Override
  public void onCreate(Bundle state) {
    long setup = launchTiming205.now();
    super.onCreate(state);
    root = new FrameLayout(this);
    root.setBackgroundColor(0xff0c131b);
    root.setDescendantFocusability(ViewGroup.FOCUS_BLOCK_DESCENDANTS);
    root.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO_HIDE_DESCENDANTS);
    launchHost199 = new FrameLayout(this);
    launchHost199.addView(root, new FrameLayout.LayoutParams(-1,-1));
    launchTitle199 = new LaunchTitle199(this, this::dismissLaunch199);
    launchHost199.addView(launchTitle199, new FrameLayout.LayoutParams(-1,-1));
    setContentView(launchHost199);
    launchTitle199.requestFocus();
    skipLaunchTap199 = state!=null && state.getBoolean("launch-consumed199");
    restoreOptions199 = skipLaunchTap199 && state.getBoolean("launch-options199");
    releaseUpdates = new UpdateUi198(this);
    if(state!=null) {
      optionsScrollY = state.getInt("options-scroll-y");
      pendingMapMultiplayer=state.getBoolean("map-import-multiplayer",false);
      pendingMapExpansion=state.getBoolean("map-import-expansion",true);
    }
    inputManager = (InputManager) getSystemService(INPUT_SERVICE);
    android.content.IntentFilter storageEvents = new android.content.IntentFilter();
    storageEvents.addAction(Intent.ACTION_MEDIA_MOUNTED);
    storageEvents.addAction(Intent.ACTION_MEDIA_UNMOUNTED);
    storageEvents.addAction(Intent.ACTION_MEDIA_EJECT);
    storageEvents.addAction(Intent.ACTION_MEDIA_REMOVED);
    storageEvents.addAction(Intent.ACTION_MEDIA_BAD_REMOVAL);
    storageEvents.addDataScheme("file");
    registerReceiver(storageReceiver, storageEvents);
    getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
    root.setOnApplyWindowInsetsListener(
        (v, insets) -> {
          int left = 0, top = 0, right = 0, bottom = 0;
          android.content.SharedPreferences display = NativePreferences.open(this);
          boolean extend = !optionsVisible && display.getBoolean("wide", false)
              && display.getBoolean("wide-over-camera", false);
          if (!extend && Build.VERSION.SDK_INT >= 28 && insets.getDisplayCutout() != null) {
            left = insets.getDisplayCutout().getSafeInsetLeft();
            right = insets.getDisplayCutout().getSafeInsetRight();
            top = insets.getDisplayCutout().getSafeInsetTop();
            bottom = insets.getDisplayCutout().getSafeInsetBottom();
          }
          // The IME overlays the game. Only physical display cutouts change its
          // drawing bounds; keyboard visibility must never resize the renderer.
          v.setPadding(left, top, right, bottom);
          return insets;
        });
    fullscreen();
    launchTiming205.since("Activity", "Create title view, input and window", setup);
    loadLaunchTitle200();
  }

  private void loadLaunchTitle200() {
    long submitted = launchTiming205.now();
    io.execute(() -> {
      if (launchClosed199) return;
      final android.graphics.Bitmap image;
      final NativeArt.Font font;
      try (LaunchTiming205.Binding binding = launchTiming205.bind()) {
        launchTiming205.since("Scheduling", "Title worker queue", submitted);
        android.graphics.Bitmap artwork = null;
        NativeArt.Font caption = null;
        try {
          if (!GameDataOperation.busy() && GameDataStorage.available(this)) {
            boolean expansion = NativePreferences.open(this).getBoolean("expansion", false);
            File data = gameDataDir();
            artwork = ImportedTitle200.load(new File(data,"mpq"),hd2SpriteRoot(),expansion);
            caption = ImportedTitle200.caption201(data,engineCacheDirectory210());
          } else LaunchTiming205.note("Title", "Artwork and font skipped (import busy or storage unavailable)");
        } catch (RuntimeException | OutOfMemoryError | LinkageError unavailable) {
          LaunchTiming205.note("Title", "Using available title elements after a load error");
        }
        launchTiming205.mark("Title art and font ready");
        image = artwork;
        font = caption;
      }
      long posted = launchTiming205.now();
      runOnUiThread(() -> {
        if (launchClosed199 || isFinishing() || launchTitle199 == null) return;
        launchTiming205.since("Scheduling", "Title worker to UI", posted);
        long beforeDraw = launchTiming205.now();
        launchTitle199.setCaption201(font);
        launchTitle199.presentArtwork200(image, () -> {
          launchTitleDrawn205 = true;
          launchTiming205.since("Title", "Set artwork to first draw callback", beforeDraw);
          launchTiming205.mark("Title drawn");
          routeLaunch199();
        });
        // Preparation overlaps drawing the title.
        prepareLaunch199();
      });
    });
  }

  private void prepareLaunch199() {
    if (launchClosed199 || isFinishing()) return;
    long submitted = launchTiming205.now();
    io.execute(() -> {
      try (LaunchTiming205.Binding binding = launchTiming205.bind()) {
        launchTiming205.since("Scheduling", "Preparation worker queue", submitted);
        long wait = launchTiming205.now();
        synchronized (launchDataLock199) {
          if (launchClosed199) return;
          launchTiming205.since("Scheduling", "Wait for import preparation lock", wait);
          try {
            if (!skipLaunchTap199 && !GameDataOperation.busy() && GameDataStorage.available(this)) {
              try (LaunchTiming205.Span span = LaunchTiming205.span("Audio", "Early title music setup")) {
                android.content.SharedPreferences prefs = NativePreferences.open(this);
                byte[] track = LaunchMusic201.read(gameDataDir(),engineCacheDirectory210(),prefs.getBoolean("expansion",false));
                if (!launchClosed199) launchMusic201.play(this,prefs,track);
              } catch (RuntimeException | OutOfMemoryError | LinkageError optionalAudio) {
                LaunchTiming205.note("Audio", "Early title music setup failed");
                AppDiagnostics.recordFailure("Title music",optionalAudio);
              }
            } else LaunchTiming205.note("Audio", "Early title music skipped (restored screen, import busy or storage unavailable)");
            launchTiming205.mark("Title audio checked");
            try (LaunchTiming205.Span span = LaunchTiming205.span("Recovery", "Install diagnostics")) {
              AppDiagnostics.install(this);
            }
            try (LaunchTiming205.Span span = LaunchTiming205.span("Recovery", "Initialize session caches")) {
              NativeCache.beginSession(getCacheDir());
            }
            try (LaunchTiming205.Span span = LaunchTiming205.span("Recovery", "Clean legacy import staging")) {
              reclaimColdImport210();
            }
            try {
              android.content.res.AssetManager assets = getAssets();
              PortText.setTableLoader(() -> {
                try (LaunchTiming205.Span span = LaunchTiming205.span("Language text", "Read bundled UI translations")) {
                  PortText.load(assets.open("native/ui-languages.tsv"));
                } catch (IOException e) { AppDiagnostics.recordFailure("UI translations", e); }
              });
              try (LaunchTiming205.Span span = LaunchTiming205.span("Language text", "Read stock UI translations")) {
                StockText143.load(assets.open("native/game-ui-languages143.tsv"));
              }
              try (LaunchTiming205.Span span = LaunchTiming205.span("Language text", "Read stock labels")) {
                StockText143.load(assets.open("native/stock-labels143.tsv"));
              }
            } catch (IOException e) { AppDiagnostics.recordFailure("UI translations",e); }
            recoverGameData();
            launchTiming205.mark("Import recovery and stock text ready");
            if (dataRecoveryIssue.isEmpty() && !GameDataOperation.busy()) {
              boolean inspect;
              try (LaunchTiming205.Span span = LaunchTiming205.span("Recovery", "Check storage and import receipts")) {
                inspect = !restoreOptions199 && ready();
              }
              if (inspect) {
                File generation;
                try (LaunchTiming205.Span span = LaunchTiming205.span("Graphics", "Read installed graphics selection for languages")) {
                  generation = Hd2SpritePack.current(hd2SpriteRoot());
                }
                LaunchTiming205.note("Graphics", generation == null ? "No imported HD generation" : "Imported HD generation present");
                try (LaunchTiming205.Span span = LaunchTiming205.span("Language inventory", "Verify available languages")) {
                  launchLanguages204 = GameLocales149.inspectForMenu210(gameDataDir(), generation, getCacheDir());
                }
              } else LaunchTiming205.note("Language inventory", "Launch verification skipped (App Options or missing current import)");
              try (LaunchTiming205.Span span = LaunchTiming205.span("Language text", "Apply Activity language choices")) {
                refreshLanguage();
              }
            } else LaunchTiming205.note("Language inventory", "Skipped during import or recovery");
            launchTiming205.mark("Language selection ready");
            try (LaunchTiming205.Span span = LaunchTiming205.span("Recovery", "Clear old session preferences")) {
              for (String old : new String[]{"menu-health","menu-diagnostics","import-report"})
                getSharedPreferences(old,0).edit().clear().apply();
            }
          } catch (Exception | OutOfMemoryError | LinkageError problem) {
            dataRecoveryIssue="Could not prepare game data: "+problem.getMessage();
            LaunchTiming205.note("Recovery", "Startup preparation encountered an error");
            AppDiagnostics.recordFailure("Startup",problem);
          }
        }
      }
      long posted = launchTiming205.now();
      runOnUiThread(() -> {
        if (launchClosed199 || isFinishing()) return;
        launchTiming205.since("Scheduling", "Prepared data to UI", posted);
        launchDataReady199=true;
        routeLaunch199();
      });
      if (!launchClosed199) AppDiagnostics.loadPreviousExits(getApplicationContext());
    });
  }

  private void routeLaunch199() {
    if(!launchTitleDrawn205 || !launchDataReady199 || launchRouted199 || !activityResumed || launchClosed199)return;
    launchRouted199=true;
    try (LaunchTiming205.Binding binding = launchTiming205.bind();
         LaunchTiming205.Span span = LaunchTiming205.span("Activity", "Choose and attach first screen")) {
      if(MapImportState.snapshot()!=null && ready()){
        LaunchTiming205.note("Activity", "Restored map import");
        showMapImportMenu();watchMapImport();
      } else if(!restoreOptions199 && ready() && !busy()){
        LaunchTiming205.note("Activity", "Main menu");
        startTitle();
      } else {
        LaunchTiming205.note("Activity", "App Options (game menu assets skipped)");
        showHome();
      }
      while(!launchResults199.isEmpty())launchResults199.removeFirst().run();
    }
  }

  void launchMenuPresented199(NativeSurface sender) {
    if(game==sender && !optionsVisible) launchReady199();
  }

  private void launchReady199() {
    if(launchTitle199==null || launchClosed199 || !launchRouted199)return;
    launchTitle199.ready();
    launchTiming205.finish();
    if(skipLaunchTap199)dismissLaunch199();
  }

  private void dismissLaunch199() {
    if(launchTitle199==null || launchClosed199)return;
    if(game!=null)game.revealLaunch199(!skipLaunchTap199 && !optionsVisible);
    if(game==null || optionsVisible)launchMusic201.close();
    root.setDescendantFocusability(ViewGroup.FOCUS_BEFORE_DESCENDANTS);
    root.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_AUTO);
    launchTitle199.releaseArtwork();
    launchHost199.removeView(launchTitle199);
    launchTitle199=null;
    if(!optionsVisible && game!=null)game.requestFocus();
    else if(activityResumed && !importPromptShown160 && dataRecoveryIssue.isEmpty() && !busy() && !importsCurrent160())
      root.post(this::showRequiredImportDialog160);
  }

  private File missionFile(int n) {
    return ProjectFiles.existing(gameDataDir(), CampaignData.filename(CampaignCatalog.id(n)));
  }

  private boolean busy() { return importing || GameDataOperation.busy(); }

  private void showStorageUnavailable() {
    if(game!=null&&!optionsVisible)storageSuspendedGame=true;
    notice="The selected SD card is unavailable. Reinsert it to play or move game data.";
    showHome();
  }

  private void watchDataOperation() {
    root.removeCallbacks(operationRefresh);
    if(GameDataOperation.busy()) {
      waitingForDataOperation=true;
      root.postDelayed(operationRefresh,500);
    } else waitingForDataOperation=false;
  }

  private int dp(int value) {
    return Math.round(value * getResources().getDisplayMetrics().density);
  }

  File gameDataDir() { return GameDataStorage.root(this); }

  File engineCacheDirectory210() {
    return NativeCache.engineDirectory(gameDataDir(), getFilesDir(), getCacheDir());
  }

  // Only a cold process can establish that an old renderer has released its graphics generation.
  private static boolean coldImportChecked210;
  private void reclaimColdImport210() throws IOException {
    synchronized (GameDataOperation.class) {
      if (coldImportChecked210) return;
      coldImportChecked210 = true;
      if (GameDataOperation.busy() || !GameDataStorage.available(this)) return;
      File data = gameDataDir();
      File graphics = GraphicsStorage207.destination(data);
      File work = GraphicsStorage207.workRoot(data, getFilesDir(), getNoBackupFilesDir());
      ImportRecovery210.run(data, graphics, work, getCacheDir(), engineCacheDirectory210());
    }
  }

  private File dataDir() {
    File f = new File(gameDataDir(), "mpq");
    if(GameDataStorage.available(this))f.mkdirs();
    return f;
  }

  private void recoverGameData() {
    if(GameDataOperation.busy())return;
    try {
      try (LaunchTiming205.Span span = LaunchTiming205.span("Recovery", "Recover player backups")) {
        ProfileBackup151.recover(getFilesDir(),profilePreferences151());
      }
      try (LaunchTiming205.Span span = LaunchTiming205.span("Recovery", "Recover imported game data")) {
        if(GameDataStorage.available(this))GameContentImport.recover(gameDataDir());
      }
      dataRecoveryIssue="";
    }
    catch(Exception error) { dataRecoveryIssue="Could not finish recovering the previous import: "+error.getMessage(); }
  }

  private boolean ready() {
    // CoreImport175.current checks the receipt, type and length of all three archives.
    return dataRecoveryIssue.isEmpty() && GameDataStorage.available(this) && importsCurrent160();
  }

  boolean importsCurrent160() {
    return CoreImport175.current(gameDataDir())
        && ImportGeneration160.current(Hd2SpritePack.current(hd2SpriteRoot()));
  }

  void requestRequiredImport160() {
    runOnUiThread(() -> {
      if (isDestroyed() || importsCurrent160() || busy()) return;
      showHome();
      showRequiredImportDialog160();
    });
  }

  private void showRequiredImportDialog160() {
    if (launchTitle199!=null) {importPromptShown160=false;return;}
    if (isDestroyed() || busy() || importsCurrent160()
        || !GameDataStorage.available(this) || (importPrompt160 != null && importPrompt160.isShowing())) return;
    importPromptShown160 = true;
    // With a short landscape window the platform stacks the three buttons
    // outside the message scroller. Put every action inside one scroll area.
    ScrollView scroll = new ScrollView(this);
    LinearLayout panel = new LinearLayout(this);
    panel.setOrientation(LinearLayout.VERTICAL);
    panel.setPadding(dp(20),dp(10),dp(20),dp(12));
    scroll.addView(panel);
    TextView instructions = new TextView(this);
    instructions.setText(PortText.text(ImportGeneration160.explanation(Hd2SpritePack.current(hd2SpriteRoot()))));
    instructions.setTextSize(15);
    instructions.setPadding(dp(4),dp(6),dp(4),dp(8));
    Button folder = new Button(this), files = new Button(this), options = new Button(this);
    folder.setText(PortText.text("Import folder"));
    files.setText(PortText.text("Import files"));
    options.setText(PortText.text("App Options"));
    for(Button action:new Button[]{folder,files,options}) {
      action.setMinimumHeight(dp(48));
      action.setSingleLine(false);
      panel.addView(action,LinearLayout.LayoutParams.MATCH_PARENT,LinearLayout.LayoutParams.WRAP_CONTENT);
    }
    panel.addView(instructions);
    importPrompt160 = new AlertDialog.Builder(this)
        .setTitle(PortText.text("Game data update required"))
        .setView(scroll)
        .setCancelable(false)
        .create();
    final AlertDialog prompt=importPrompt160;
    folder.setOnClickListener(v->{prompt.dismiss();pickInstallationFolder149();});
    files.setOnClickListener(v->{prompt.dismiss();pickFileData149();});
    options.setOnClickListener(v->prompt.dismiss());
    importPrompt160.show();
  }

  private synchronized void log(String line) {
    logs.addLast(line.length() > 700 ? line.substring(0, 700) : line);
    while (logs.size() > 100) logs.removeFirst();
  }

  private TextView text(LinearLayout parent, String value, int sp, int color) {
    TextView v = new TextView(this);
    v.setText(PortText.text(value));
    v.setTextSize(sp);
    v.setTextColor(color);
    v.setPadding(0, dp(5), 0, dp(5));
    parent.addView(v);
    return v;
  }

  private Button button(LinearLayout parent, String title, Runnable action) {
    Button v = new Button(this);
    v.setText(PortText.text(title));
    v.setAllCaps(false);
    v.setTextColor(new ColorStateList(new int[][] {new int[] {-android.R.attr.state_enabled}, new int[] {}},
        new int[] {0xff64718d, 0xffdce6ff}));
    GradientDrawable bg =
        new GradientDrawable(
            GradientDrawable.Orientation.TOP_BOTTOM, new int[] {0xff203d6c, 0xff102346});
    bg.setStroke(dp(1), 0xff496ca0);
    bg.setCornerRadius(dp(4));
    GradientDrawable disabled = new GradientDrawable();
    disabled.setColor(0xff0e1b31); disabled.setCornerRadius(dp(4)); disabled.setStroke(dp(1), 0xff263959);
    StateListDrawable states = new StateListDrawable();
    states.addState(new int[] {-android.R.attr.state_enabled}, disabled); states.addState(new int[] {}, bg);
    v.setBackground(new RippleDrawable(ColorStateList.valueOf(0x555e86d1), states, null));
    LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(-1, dp(48));
    lp.topMargin = dp(6); lp.bottomMargin = dp(4);
    parent.addView(v, lp);
    v.setOnClickListener(w -> action.run());
    return v;
  }

  private final class OptionsScrollView extends ScrollView {
    boolean fullPage;

    OptionsScrollView() { super(MainActivity.this); }

    @Override protected void onMeasure(int widthSpec, int heightSpec) {
      int width = Math.min(dp(840), View.MeasureSpec.getSize(widthSpec));
      super.onMeasure(View.MeasureSpec.makeMeasureSpec(width, View.MeasureSpec.EXACTLY), heightSpec);
    }

    @Override protected void onLayout(boolean changed, int l, int t, int r, int b) {
      boolean firstLayout = !isLaidOut();
      super.onLayout(changed, l, t, r, b);
      if (firstLayout && fullPage) scrollTo(0, optionsScrollY);
    }
  }

  private void rememberOptionsPosition() {
    View current = root.getChildAt(0);
    if (current instanceof OptionsScrollView && ((OptionsScrollView) current).fullPage && current.isLaidOut())
      optionsScrollY = current.getScrollY();
  }

  private void showHome() {
    if (launchRouted199 && launchTitle199!=null)
      root.post(() -> {if(optionsVisible)launchReady199();});
    if(launchTitle199==null)recoverGameData();
    if (optionsVisible) rememberOptionsPosition();
    else optionsScrollY = 0;
    stopGame();
    root.removeAllViews();
    OptionsScrollView scroll = new OptionsScrollView();
    scroll.setFillViewport(true);
    scroll.setClipToPadding(false);
    LinearLayout panel = new LinearLayout(this);
    panel.setOrientation(LinearLayout.VERTICAL);
    panel.setPadding(dp(28), dp(18), dp(28), dp(28));
    scroll.addView(panel);
    root.addView(scroll, new FrameLayout.LayoutParams(-1, -1, android.view.Gravity.CENTER_HORIZONTAL));
    if(GameDataOperation.busy())notice=GameDataOperation.message();
    watchDataOperation();
    text(panel, "App Options", 25, 0xffdce6ff);
    text(panel, "StarDroid · " + BuildConfig.VERSION_NAME, 13, 0xff8da4cf);
    if (!GameDataOperation.busy() && ready())
      button(panel, storageSuspendedGame ? "Resume Game" : "Return to main menu", this::startTitle).setEnabled(!busy());
    button(panel, "Check for updates", releaseUpdates::check).setEnabled(!busy());
    if(GameDataOperation.busy()) {
      noticeView=text(panel,GameDataOperation.message(),14,0xffc5cfeb);
      if(remasteredImportActive)button(panel,remasteredCancelRequested?"Cancelling…":"Cancel import",()->{
        remasteredCancelRequested=true;showHome();
      }).setEnabled(!remasteredCancelRequested);
      return;
    }
    if(!dataRecoveryIssue.isEmpty()) {
      noticeView=text(panel,dataRecoveryIssue,14,0xffe0c782);
      button(panel,"Retry recovery",()->{recoverGameData();if(dataRecoveryIssue.isEmpty())refreshLanguage();showHome();});
      return;
    }
    scroll.fullPage = true;
    noticeView = notice.isEmpty() ? null : text(panel, notice, 14, 0xffc5cfeb);
    showPatchVersion118(panel);
    if (!importsCurrent160()) {
      LinearLayout required160 = section(panel, "Game data update required");
      text(required160, ImportGeneration160.explanation(Hd2SpritePack.current(hd2SpriteRoot())), 14, 0xffe0c782);
      button(required160, "Import folder", this::pickInstallationFolder149).setEnabled(GameDataStorage.available(this));
      button(required160, "Import files", this::pickFileData149).setEnabled(GameDataStorage.available(this));
      if (!importPromptShown160) {
        importPromptShown160 = true;
        root.post(this::showRequiredImportDialog160);
      }
    }
    LinearLayout language = section(panel, "Languages");
    GameLocales149.Selection languages = GameLocales149.inspect(gameDataDir(), Hd2SpritePack.current(hd2SpriteRoot()));
    text(language, "App and game text", 15, 0xffc5cfeb);
    button(language, languageValue149(languages, true), () -> chooseLanguage149(true)).setEnabled(!busy());
    text(language, "Menus, unit names, mission titles, story cards and subtitles.", 13, 0xff8da4cf);
    TextView campaignLanguageHeading = text(language, "Campaign and voices", 15, 0xffc5cfeb);
    campaignLanguageHeading.setPadding(0, dp(14), 0, dp(5));
    boolean hasMediaLanguages = languages.mediaCodes().length > 0;
    button(language, hasMediaLanguages ? languageValue149(languages, false) : "No game languages installed",
        () -> chooseLanguage149(false)).setEnabled(!busy());
    text(language, "Mission briefings, unit voices and movie audio.", 13, 0xff8da4cf);
    text(language, "Download the language in StarCraft, then import the complete installation again.", 13, 0xff8da4cf);
    LinearLayout storage = section(panel, "Game data storage");
    text(storage, GameDataStorage.internal(this)?"Internal storage":"SD card", 15, 0xffc5cfeb);
    button(storage,GameDataOperation.moving()?"Moving game data…":"Change data storage",this::chooseDataStorage).setEnabled(!busy());
    text(storage, "Saves, replays and player settings stay in internal storage.", 13, 0xff8da4cf);
    if(!GameDataStorage.available(this))text(storage,"The selected SD card is unavailable. Reinsert it to play or move game data.",14,0xffe0c782);
    if(GameDataStorage.cards(this).isEmpty())text(storage,"No writable SD card detected.",13,0xff8da4cf);
    button(panel,"Player statistics",this::showPlayerStatistics195).setEnabled(!busy());
    LinearLayout campaignProgress = section(panel, "Campaign progress");
    button(campaignProgress, "Unlock all missions", this::chooseCampaignUnlock152).setEnabled(!busy());
    text(campaignProgress, "Choose a Player ID to unlock every campaign mission. Completed-mission check marks stay unchanged.", 13, 0xff8da4cf);
    LinearLayout profiles = section(panel, "Player backup");
    text(profiles, "Player IDs, statistics, campaign progress and all saved games. Keep the exported ZIP outside the app to restore it after reinstalling.", 13, 0xff8da4cf);
    button(profiles, "Export", () -> pickProfile151(false)).setEnabled(!busy());
    button(profiles, "Import", () -> pickProfile151(true)).setEnabled(!busy());
    LinearLayout setup = section(panel, "Game files");
    button(setup, importing ? "Importing…" : "Import game files", () -> pickData())
        .setEnabled(!busy() && GameDataStorage.available(this));
    text(
        setup,
        "Import a complete StarCraft: Remastered installation (Data + .build.info) to install Classic game data and the included campaigns too.\n\n"
            + "Or use original files: StarDat.mpq, BrooDat.mpq, Patch_rt.mpq\n"
            + "StarCraft campaign and movies: StarCraft.mpq\n"
            + "Brood War campaign and movies: BroodWar.mpq\n"
            + "Original Install.exe files and ZIP or RAR packs are also accepted. For split RARs, select all parts together.",
        14,
        0xffc5cfeb);
    text(setup, "The StarDroid source download is developer code, not game data. Import files from your own StarCraft installation.", 13, 0xff8da4cf);
    RemasteredExtras212 extras = RemasteredExtras212.inspect(hd2SpriteRoot(), Hd2Catalog.files);
    showBattlefieldSprites(panel, extras);
    int installedSprites = extras.spriteCount;
    LinearLayout installed = section(panel, "Installed content");
    text(installed, (installedSprites > 0 ? "✓ " : "○ ") + "Remastered graphics"
        + (installedSprites > 0 ? " · " + installedSprites + " sprite animation types" : ""),
        14, installedSprites > 0 ? 0xffa6c8ac : 0xffe0c782);
    if (installedSprites > 0 && CarbotPack141.available(extras.selection.directory))
      text(installed, "✓ Carbot graphics", 14, 0xffa6c8ac);
    showInstalledExtra(installed, "Console skins", extras.installedConsoleSkins.size(),
        ConsoleSkin211.values().length, extras.imported());
    showInstalledExtra(installed, "Building skins", Integer.bitCount(extras.buildingSkins),
        Hd2SpritePack.STRUCTURE_NAMES.length, extras.imported());
    showInstalledExtra(installed, "Animated water", extras.waterTilesets,
        AnimatedWater212.TILESET_COUNT, extras.imported());
    for (String name : MPQS)
      text(
          installed,
          (new File(dataDir(), name).length() >= 32 ? "Ready   " : "Missing   ") + name,
          14,
          new File(dataDir(), name).length() >= 32 ? 0xffa6c8ac : 0xffe0c782);
    for (boolean expansion : new boolean[] {false, true}) {
      int have = 0, total = 0;
      for (Object[] item : CampaignCatalog.ALL) {
        int code = (Integer) item[0];
        if (CampaignCatalog.expansion(code) == expansion) {
          total++;
          if (missionFile(code).length() > 0) have++;
        }
      }
      text(
          installed,
          (have == total ? "✓ " : "○ ")
              + (expansion ? "Brood War" : "StarCraft")
              + " · "
              + have
              + " / "
              + total
              + " maps",
          14,
          0xffc5cfeb);
    }
    text(installed, InterfaceData.installedSummary(interfaceFile()), 14, 0xffc5cfeb);
    showInstalledMusic262(installed);
    java.util.Set<String> availableMovies = StoryData.installedMovies(gameDataDir());
    availableMovies.addAll(ClassicMovies140.installedCinematics(extras.selection.directory));
    for (boolean expansion : new boolean[] {false, true}) {
      int total = 1, have = availableMovies.contains(expansion ? "smk/starxintr.smk" : "smk/starintr.smk") ? 1 : 0;
      for (CinematicCatalog.Entry entry : CinematicCatalog.ALL) if (entry.expansion() == expansion) {
        total++;
        if (availableMovies.contains(entry.file)) have++;
      }
      text(installed, (expansion ? "Brood War" : "StarCraft") + " · " + have + " / " + total
          + " movies", 14, have == total ? 0xffa6c8ac : 0xffe0c782);
    }
  }

  private void showInstalledMusic262(LinearLayout parent) {
    final File directory = gameDataDir();
    final long request = patchVersionRequest118;
    boolean available = GameDataStorage.available(this);
    String pending = PortText.text(!available ? "Unavailable" : busy() ? "Updating…" : "Checking…");
    TextView music = text(parent, PortText.text("Music") + " · " + pending, 14, 0xffc5cfeb);
    TextView radio = text(parent, "Radio Free Zerg · " + pending, 14, 0xffc5cfeb);
    if (!available || busy()) return;
    io.execute(() -> {
      MusicData.Contents bw = MusicData.inspect(ProjectFiles.existing(directory, "StarDroid-Music-BroodWar.zip"));
      MusicData.Contents sc = MusicData.inspect(ProjectFiles.existing(directory, MusicData.NAME));
      boolean hasRadio = bw == MusicData.Contents.WITH_RADIO || sc == MusicData.Contents.WITH_RADIO;
      boolean hasMusic = hasRadio || bw == MusicData.Contents.MUSIC || sc == MusicData.Contents.MUSIC;
      boolean damaged = bw == MusicData.Contents.DAMAGED || sc == MusicData.Contents.DAMAGED;
      runOnUiThread(() -> {
        if (isDestroyed() || !optionsVisible || request != patchVersionRequest118 || busy()
            || !GameDataStorage.available(this) || !directory.equals(gameDataDir())) return;
        music.setText((hasMusic ? "✓ " : "○ ") + PortText.text("Music"));
        music.setTextColor(hasMusic ? 0xffa6c8ac : 0xffe0c782);
        String status = hasRadio ? PortText.text("Installed")
            : PortText.text(damaged ? "Check music files" : "Not installed");
        radio.setText((hasRadio ? "✓ " : "○ ") + "Radio Free Zerg · " + status);
        radio.setTextColor(hasRadio ? 0xffa6c8ac : 0xffe0c782);
      });
    });
  }

  private void showInstalledExtra(LinearLayout parent, String label, int have, int total, boolean imported) {
    boolean complete = have == total;
    String row = (complete ? "✓ " : "○ ") + PortText.text(label) + " · " + have + " / " + total;
    if (imported && !complete) row += " (" + PortText.text("re-import Remastered data") + ")";
    text(parent, row, 14, complete ? 0xffa6c8ac : 0xffe0c782);
  }

  private void showPatchVersion118(LinearLayout panel) {
    final long request = ++patchVersionRequest118;
    final File directory = dataDir();
    final boolean available = GameDataStorage.available(this);
    final TextView target = patchVersionView118 = text(panel,
        GameDataPatch118.label(!available ? "Unavailable" : busy() ? "Updating…" : "Checking…"),
        13, 0xff8da4cf);
    if (!available || busy()) return;
    io.execute(() -> {
      final GameDataPatch118.Result result = GameDataPatch118.inspect(directory);
      runOnUiThread(() -> {
        if (isDestroyed() || !optionsVisible || target != patchVersionView118
            || request != patchVersionRequest118 || busy()
            || !GameDataStorage.available(this) || !directory.equals(dataDir())) return;
        target.setText(GameDataPatch118.label(result));
      });
    });
  }

  private volatile GameLocales149.Selection launchLanguages204;

  boolean consumeLaunchLanguages204(File data, File graphics) {
    GameLocales149.Selection verified = launchLanguages204;
    launchLanguages204 = null;
    // A changed installation or intervening language refresh requires a fresh scan.
    return verified != null && verified == GameLocales149.inspect(data,graphics);
  }

  private void refreshLanguage() {
    String detected;
    try (LaunchTiming205.Span span = LaunchTiming205.span("Language text", "Detect installed archive text encoding")) {
      detected = GameLanguage.installedLanguage(dataDir());
    }
    GameLanguage.selectDataLanguage(detected);
    android.content.SharedPreferences p = NativePreferences.open(this);
    GameLanguage.selectMapText(p.getString("custom-map-text-language", "auto"));
    String code = p.getString("ui-language", "en");
    boolean automatic = p.getBoolean("ui-language-auto", code.equals("en"));
    GameLocales149.Selection languages = game == null
        ? GameLocales149.configure(gameDataDir(), Hd2SpritePack.current(hd2SpriteRoot()), automatic ? "auto" : code,
            p.getString("media-language149", "auto"))
        : GameLocales149.inspect(gameDataDir(), Hd2SpritePack.current(hd2SpriteRoot()));
    try (LaunchTiming205.Span span = LaunchTiming205.span("Language text", "Select app UI translations")) {
      PortText.select(languages.resolveText(automatic ? "auto" : code));
    }
    // Preserve the imported locale, including languages without bundled app
    // captions. PortText's English fallback must not overwrite that choice.
    p.edit().putBoolean("ui-language-auto", automatic).putBoolean("russian-data", GameLanguage.russianData).apply();
  }

  private void chooseDataStorage() {
    if(busy())return;
    Runnable choose=()->{
      if(busy()||isDestroyed())return;
      final List<File> locations=new ArrayList<File>();locations.add(getFilesDir());locations.addAll(GameDataStorage.cards(this));
      String[] labels=new String[locations.size()];labels[0]=PortText.text("Internal storage");
      for(int i=1;i<labels.length;i++)labels[i]=PortText.text("SD card")+(labels.length>2?" "+i:"");
      int current=locations.indexOf(gameDataDir());
      new AlertDialog.Builder(this).setTitle(PortText.text("Game data storage"))
          .setSingleChoiceItems(labels,current,(dialog,which)->{
            if(locations.get(which).equals(gameDataDir())){dialog.dismiss();return;}
            dialog.dismiss();
            if(!GameDataStorage.available(this)){notice="The selected SD card is unavailable. Reinsert it to play or move game data.";showHome();return;}
            new AlertDialog.Builder(this).setTitle(PortText.text("Move game data?"))
                .setMessage(PortText.text("Existing imported files will be moved and new imports will use this location. Saves and settings stay on this device. App-specific files are removed when the app is uninstalled."))
                .setPositiveButton(PortText.text("Move game data"),(d,w)->moveData(locations.get(which)))
                .setNegativeButton(PortText.text("Cancel"),null).show();
          }).setNegativeButton(PortText.text("Cancel"),null).show();
    };
    if(game==null)choose.run();else game.checkDataMove(allowed->{if(allowed)choose.run();else{notice="Return to the main menu before moving game data.";showHome();}});
  }

  private void moveData(File destination) {
    if(busy())return;
    final NativeSurface previous=game;
    Runnable begin=()->{
      if(busy()||isDestroyed())return;
      final GameDataOperation.Lease lease=GameDataOperation.begin("Moving game data…");
      if(lease==null)return;
      dataLease=lease;notice="Moving game data…";
      final File source=gameDataDir();
      if(previous!=null)previous.shutdown();
      showHome();
      io.execute(()->{
        String result;
        try {
          if(previous!=null)previous.awaitShutdown();
          if(!GameDataStorage.available(this,source)||!GameDataStorage.available(this,destination))throw new IOException("Game data storage is unavailable.");
          if(!destination.isDirectory()&&!destination.mkdirs())throw new IOException("Cannot create game data folder.");
          GraphicsStorage207.move(source,destination,getFilesDir(),()->{
            if(!GameDataStorage.available(this,source)||!GameDataStorage.available(this,destination))throw new IOException("Game data storage is unavailable.");
          },()->{
            GameDataStorage.syncImportedDirectories(destination);
            String path=destination.equals(getFilesDir())?"":destination.getCanonicalPath();
            if(!getSharedPreferences(GameDataStorage.PREFS,0).edit().putString(GameDataStorage.KEY,path).commit()){
              getSharedPreferences(GameDataStorage.PREFS,0).edit().putString(GameDataStorage.KEY,source.equals(getFilesDir())?"":source.getCanonicalPath()).commit();
              throw new IOException("Cannot save data storage setting.");
            }
          },(done,total)->importProgress(PortText.text("Moving game data…")+" "+done+" / "+total));
          if (GameDataStorage.available(this,source))
            NativeCache.discardDerivedArchives(NativeCache.engineDirectory(source,getFilesDir(),getCacheDir()));
          result="Game data moved.";
        }catch(Exception e){result="Game data move failed: "+e.getMessage();}
        final String message=result;
        runOnUiThread(()->{if(game==previous)game=null;dataLease=null;GameDataOperation.finish(lease,message);notice=message;refreshLanguage();if(!isDestroyed())showHome();});
      });
    };
    if(previous==null)begin.run();else previous.checkDataMove(allowed->{if(allowed)begin.run();else{notice="Return to the main menu before moving game data.";showHome();}});
  }

  private String languagePreference149(boolean textLanguage) {
    android.content.SharedPreferences p = NativePreferences.open(this);
    if (!textLanguage) return p.getString("media-language149", "auto");
    String code = p.getString("ui-language", "en");
    return p.getBoolean("ui-language-auto", code.equals("en")) ? "auto" : code;
  }

  private String languageValue149(GameLocales149.Selection languages, boolean textLanguage) {
    String preference = languagePreference149(textLanguage);
    String effective = textLanguage ? languages.resolveText(preference) : languages.resolveMedia(preference);
    String label = GameLocales149.languageName(effective);
    if ("auto".equals(preference)) label = PortText.text("Automatic") + " · " + label;
    else if (!preference.equals(effective)) label = GameLocales149.languageName(preference) + " → " + label;
    if (!textLanguage && languages.capabilities150(effective).hasAnyMedia()) {
      int voices = languages.capabilities150(effective).unitVoiceFiles;
      if (voices < 3) label += " (" + PortText.text("Unit voices") + " · " + PortText.text(voices == 0 ? "Not installed" : "Partial") + ")";
    }
    return label;
  }

  private String languageChoiceLabel150(GameLocales149.Selection languages, String code, boolean textLanguage) {
    GameLocales149.Capability content = languages.capabilities150(code);
    boolean present = textLanguage ? content.appText || content.menuText || content.hasGameText() : content.hasAnyMedia();
    String status = !present ? "Not installed" : content.missing150(textLanguage).length > 0 ? "Partial" : "";
    return GameLocales149.languageName(code) + (status.isEmpty() ? "" : " · " + PortText.text(status));
  }

  private void chooseLanguage149(boolean textLanguage) {
    if (busy() || isDestroyed()) return;
    checkLanguageData150(languages -> showLanguageChoices150(languages, textLanguage));
  }

  private void checkLanguageData150(java.util.function.Consumer<GameLocales149.Selection> checked) {
    final int request = ++languageCheck150;
    final File directory = gameDataDir(), generation = Hd2SpritePack.current(hd2SpriteRoot());
    io.execute(() -> {
      try {
        GameLocales149.Selection languages =
            GameLocales149.refreshCampaignVoices207(directory, generation, getCacheDir());
        runOnUiThread(() -> {
          if (!busy() && !isDestroyed() && request == languageCheck150) checked.accept(languages);
        });
      } catch (RuntimeException error) {
        runOnUiThread(() -> {
          if (busy() || isDestroyed() || request != languageCheck150) return;
          notice = "Could not check installed languages."; showHome();
        });
      }
    });
  }

  private void showLanguageChoices150(GameLocales149.Selection languages, boolean textLanguage) {
    String[] known = GameLocales149.allCodes150();
    String[] codes = new String[known.length + 1], labels = new String[codes.length];
    codes[0] = "auto";
    String automatic = textLanguage ? languages.resolveText("auto") : languages.resolveMedia("auto");
    labels[0] = PortText.text("Automatic") + " · " + GameLocales149.languageName(automatic);
    for (int i = 0; i < known.length; i++) {
      codes[i + 1] = known[i]; labels[i + 1] = languageChoiceLabel150(languages, known[i], textLanguage);
    }
    int selected = java.util.Arrays.asList(codes).indexOf(languagePreference149(textLanguage));
    new AlertDialog.Builder(this).setTitle(PortText.text(textLanguage ? "App and game text" : "Campaign and voices"))
        .setSingleChoiceItems(labels, selected, (dialog, which) -> {
          dialog.dismiss();
          // Check missing files even when the user selects the stored preference.
          if (which >= 0 && which < codes.length) applyLanguage149(textLanguage, codes[which]);
        }).setNegativeButton(PortText.text("Cancel"), null).show();
  }

  private boolean languageChoiceReady150(GameLocales149.Selection languages, boolean textLanguage,
                                        String code, String acceptedMissing) {
    if ("auto".equals(code)) return true;
    GameLocales149.Capability content = languages.capabilities150(code);
    boolean present = textLanguage ? content.appText || content.menuText || content.hasGameText() : content.hasAnyMedia();
    String name = GameLocales149.languageName(code);
    String install = PortText.text("Download the language in StarCraft, then import the complete installation again.");
    if (!present) {
      new AlertDialog.Builder(this).setTitle(PortText.text("Language not installed"))
          .setMessage(name + "\n\n" + PortText.text("The selected language was not found in your imported game data.")
              + "\n\n" + install)
          .setPositiveButton(PortText.text("OK"), null).show();
      return false;
    }
    String[] missing = content.missing150(textLanguage);
    if (missing.length == 0) return true;
    String signature = String.join("|", missing);
    if (signature.equals(acceptedMissing)) return true;
    String message;
    if (textLanguage) message = PortText.text("App text is available, but game text is not installed.");
    else {
      ArrayList<String> translated = new ArrayList<>();
      for (String item : missing) translated.add("• " + PortText.text(item));
      message = PortText.text("Missing") + ":\n" + String.join("\n", translated)
          + "\n\n" + PortText.text("Missing content will use English or another installed language.");
    }
    new AlertDialog.Builder(this).setTitle(PortText.text(textLanguage ? "Game text not found" : "Some language files are missing"))
        .setMessage(name + "\n\n" + message + "\n\n" + install)
        .setPositiveButton(PortText.text(textLanguage ? "Use app text only" : "Use available data"),
            (dialog, which) -> applyLanguage150(textLanguage, code, signature))
        .setNegativeButton(PortText.text("Cancel"), null).show();
    return false;
  }

  private void applyLanguage149(boolean textLanguage, String code) {
    applyLanguage150(textLanguage, code, null);
  }

  private void applyLanguage150(boolean textLanguage, String code, String acceptedMissing) {
    if (busy() || isDestroyed()) return;
    checkLanguageData150(languages -> applyCheckedLanguage150(languages, textLanguage, code, acceptedMissing));
  }

  private void applyCheckedLanguage150(GameLocales149.Selection languages, boolean textLanguage,
                                       String code, String acceptedMissing) {
    if (!languageChoiceReady150(languages, textLanguage, code, acceptedMissing)) return;
    if (code.equals(languagePreference149(textLanguage))) return;
    final NativeSurface previous = game;
    final int requestedCheck = languageCheck150;
    Runnable begin = () -> {
      if (busy() || isDestroyed() || requestedCheck != languageCheck150) return;
      // Data may be removed while the confirmation or engine-state check is open.
      checkLanguageData150(current -> {
        if (game != previous) return;
        if (!languageChoiceReady150(current, textLanguage, code, acceptedMissing)) return;
        if (code.equals(languagePreference149(textLanguage))) return;
        final int approvedCheck = languageCheck150;
        Runnable commit = () -> {
          if (busy() || isDestroyed() || game != previous || approvedCheck != languageCheck150) return;
          final GameDataOperation.Lease lease = GameDataOperation.begin("Changing language…");
          if (lease == null) return;
          dataLease = lease;
          if (previous != null) previous.shutdown();
          showHome();
          io.execute(() -> {
            String result = "";
            try {
              if (previous != null) previous.awaitShutdown();
              android.content.SharedPreferences.Editor edit = NativePreferences.open(this).edit();
              if (textLanguage) {
                edit.putBoolean("ui-language-auto", "auto".equals(code));
                if (!"auto".equals(code)) edit.putString("ui-language", code);
              } else edit.putString("media-language149", code);
              if (!edit.commit()) throw new IOException("Could not save the language setting.");
            } catch (IOException | RuntimeException error) { result = error.getMessage(); }
            final String message = result;
            runOnUiThread(() -> {
              if (game == previous) game = null;
              dataLease = null; GameDataOperation.finish(lease, message); notice = message;
              refreshLanguage();
              if (!isDestroyed()) showHome();
            });
          });
        };
        // The player may enter a match while the background file check runs.
        if (previous == null) commit.run();
        else previous.checkDataMove(allowed -> {
          if (approvedCheck != languageCheck150 || game != previous || isDestroyed()) return;
          if (allowed) commit.run();
          else { notice = "Return to the main menu before changing language."; showHome(); }
        });
      });
    };
    if (previous == null) begin.run();
    else previous.checkDataMove(allowed -> {
      if (requestedCheck != languageCheck150 || game != previous || isDestroyed()) return;
      if (allowed) begin.run();
      else { notice = "Return to the main menu before changing language."; showHome(); }
    });
  }

  private LinearLayout section(LinearLayout parent, String heading) {
    LinearLayout panel = new LinearLayout(this);
    panel.setOrientation(LinearLayout.VERTICAL);
    panel.setPadding(dp(18), dp(12), dp(18), dp(14));
    GradientDrawable bg = new GradientDrawable();
    bg.setColor(0xff0a1732);
    bg.setStroke(dp(1), 0xff304b7c);
    bg.setCornerRadius(dp(6));
    panel.setBackground(bg);
    LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(-1, -2);
    lp.topMargin = dp(14);
    parent.addView(panel, lp);
    text(panel, heading, 18, 0xffdce6ff);
    return panel;
  }

  private File storyFile() {
    return ProjectFiles.existing(gameDataDir(), StoryData.NAME);
  }

  private File movieFile() {
    return ProjectFiles.existing(gameDataDir(), StoryData.MOVIES);
  }

  private File interfaceFile() {
    return ProjectFiles.existing(gameDataDir(), InterfaceData.NAME);
  }

  private void importProgress(String value) {
    GameDataOperation.update(dataLease,value);
    runOnUiThread(
        () -> {
          notice = value;
          if (!isDestroyed() && noticeView != null) noticeView.setText(PortText.text(value));
        });
  }

  private File archiveWork170() {
    return GraphicsStorage207.workRoot(gameDataDir(),getFilesDir(),getNoBackupFilesDir());
  }

  private String importContent(ArchiveImports.Group group, ArchiveImports.Progress progress) throws IOException {
    try(ArchiveImports.Prepared prepared=ArchiveImports.prepare(group,archiveWork170(),
        GameArchiveImport145.limits(group.name),GameArchiveImport145::accept,progress)) {
      if (GameArchiveImport145.remastered(prepared)) {
        return installRemastered145(GameArchiveImport145.source(prepared), installationProgress145(progress)).summary();
      }
      return installGameContent199(prepared,group.name,progress);
    }
  }

  private String installGameContent199(ArchiveImports.Prepared prepared,String name,ArchiveImports.Progress progress) throws IOException {
    return GameContentImport.install(prepared,name,gameDataDir(),id->{
      ArrayList<String> names=new ArrayList<>();
      try(BufferedReader reader=new BufferedReader(new InputStreamReader(
          getAssets().open("missions/"+id+"-files.txt"),"UTF-8"))) {
        String line;while((line=reader.readLine())!=null)if(!line.trim().isEmpty())names.add(line.trim());
      }
      return names;
    },progress);
  }

  private ArchiveImports.Progress archiveProgress(GameDataOperation.Lease lease, NativeSurface replayView) {
    final long[] lastUpdate={0};
    return (message,done,total)->{
      long now=android.os.SystemClock.uptimeMillis();
      if(now-lastUpdate[0]>=200 || total>0 && done==total) {
        lastUpdate[0]=now;
        String text=message+(total>0?" "+Math.min(100,done*100/total)+"%":"");
        GameDataOperation.update(lease,text);
        if(replayView!=null)replayView.replayImportProgress(text);
      }
      return !Thread.currentThread().isInterrupted();
    };
  }

  File hd2SpriteRoot() { return GraphicsStorage207.readRoot(gameDataDir(), getFilesDir()); }

  private static final class Hd2Catalog {
    static final Set<String> files = Hd2SpritePack.supportedFiles(NativeBridge.hd2SpriteIds());
  }

  private boolean graphicsChangesAllowed133() {
    return game == null || game.graphicsChangesAllowed133();
  }

  private void showBattlefieldSprites(LinearLayout parent, RemasteredExtras212 extras) {
    LinearLayout panel = section(parent, "Graphics");
    final File root = hd2SpriteRoot();
    int count = extras.spriteCount;
    Hd2SpritePack.Selection selected = extras.selection;
    boolean enabled = selected.enabled;
    text(panel, "Graphic mode select", 15, 0xffc5cfeb);
    if (count == 0)
      text(panel, "Add Remastered graphics using Import game files.", 13, 0xff8da4cf);
    if (count > 0) {
      RadioGroup modes = new RadioGroup(this);
      modes.setOrientation(RadioGroup.HORIZONTAL);
      String[] labels = {"Classic", "Remastered"};
      for (int i = 0; i < labels.length; i++) {
        RadioButton choice = new RadioButton(this);
        choice.setId(i + 1);
        choice.setText(labels[i]);
        choice.setTextColor(0xffc5cfeb);
        choice.setButtonTintList(ColorStateList.valueOf(0xff9bb8ff));
        choice.setEnabled(!busy() && graphicsChangesAllowed133() && (i == 0 || count > 0));
        modes.addView(choice, new LinearLayout.LayoutParams(0, -2, 1));
      }
      modes.check(enabled ? 2 : 1);
      modes.setOnCheckedChangeListener((group, checked) -> {
        if (!graphicsChangesAllowed133()) { showHome(); return; }
        if (busy() || checked < 1 || checked > 2 || (checked == 2) == Hd2SpritePack.enabled(root)) return;
        try {
          Hd2SpritePack.setEnabled(root, checked == 2);
          if (game != null) game.graphicsSettingsChanged133();
          notice = "";
        } catch (IOException error) {
          notice = "Could not change graphics mode: " + error.getMessage();
        }
        showHome();
      });
      panel.addView(modes);
      text(panel, "EUD maps use classic graphics.", 13, 0xff8da4cf);
    }
    showRendererSettings(panel);
    showRemasteredAppearance(section(parent, "Remastered"), extras);
  }

  private void showRemasteredAppearance(LinearLayout panel, RemasteredExtras212 extras) {
    final File root = hd2SpriteRoot();
    Hd2SpritePack.Selection selected = extras.selection;
    if (extras.spriteCount > 0 && CarbotPack141.available(selected.directory)) {
      text(panel, "HD artwork", 15, 0xffc5cfeb);
      RadioGroup styles = new RadioGroup(this);
      styles.setOrientation(RadioGroup.HORIZONTAL);
      String[] artwork = {"Remastered", "Carbot"};
      for (int i = 0; i < artwork.length; i++) {
        RadioButton choice = new RadioButton(this);
        choice.setId(11 + i);
        choice.setText(artwork[i]);
        choice.setTextColor(0xffc5cfeb);
        choice.setButtonTintList(ColorStateList.valueOf(0xff9bb8ff));
        choice.setEnabled(!busy() && graphicsChangesAllowed133());
        styles.addView(choice, new LinearLayout.LayoutParams(0, -2, 1));
      }
      styles.check(selected.carbot ? 12 : 11);
      styles.setOnCheckedChangeListener((group, checked) -> {
        if (!graphicsChangesAllowed133()) { showHome(); return; }
        if (busy() || checked < 11 || checked > 12) return;
        Hd2SpritePack.Selection current = Hd2SpritePack.selection(root);
        if (!CarbotPack141.available(current.directory)) { showHome(); return; }
        if ((checked == 12) == current.carbot) return;
        try {
          Hd2SpritePack.setCarbot(root, checked == 12);
          if (game != null) game.graphicsSettingsChanged133();
          notice = "";
        } catch (IOException error) {
          notice = "Could not change artwork: " + error.getMessage();
        }
        showHome();
      });
      panel.addView(styles);
      text(panel, "Used when Remastered graphics are selected.", 13, 0xff8da4cf);
    }
    button(panel, "Building skins", () -> {
      if (canChooseSkins("Building skins", extras, extras.buildingSkins != 0, selected.carbot))
        chooseBuildingSkins(extras.buildingSkins);
    }).setEnabled(!busy() && graphicsChangesAllowed133());
    showConsoleSkins(panel, extras);
  }

  private boolean canChooseSkins(String title, RemasteredExtras212 extras, boolean installed,
      boolean needsRemasteredArtwork) {
    AlertDialog.Builder dialog = new AlertDialog.Builder(this).setTitle(PortText.text(title));
    String message;
    if (!GameDataStorage.available(this)) {
      message = "The selected SD card is unavailable. Reinsert it to play or move game data.";
    } else if (!installed || extras.spriteCount == 0) {
      message = extras.imported()
          ? "Re-import your StarCraft: Remastered game data to add these skins."
          : "Import your StarCraft: Remastered game data to add these skins.";
      dialog.setMessage(PortText.text(message))
          .setPositiveButton(PortText.text("Import game files"), (ignored, which) -> pickData())
          .setNegativeButton(android.R.string.cancel, null).show();
      return false;
    } else if (!extras.selection.enabled) {
      message = "Select Remastered under Graphic mode select to use these skins.";
    } else if (needsRemasteredArtwork) {
      message = "Select Remastered under HD artwork to use these skins.";
    } else {
      return true;
    }
    dialog.setMessage(PortText.text(message)).setPositiveButton(android.R.string.ok, null).show();
    return false;
  }

  private void chooseBuildingSkins(int available) {
    NativePreferences prefs = NativePreferences.open(this);
    int saved = prefs.getInt(Hd2SpritePack.STRUCTURE_SKINS, 0);
    int count = Integer.bitCount(available);
    String[] labels = new String[count];
    boolean[] checked = new boolean[count];
    int[] bits = new int[count];
    int row = 0;
    for (int i = 0; i < Hd2SpritePack.STRUCTURE_NAMES.length; ++i) {
      int bit = 1 << i;
      if ((available & bit) == 0) continue;
      labels[row] = PortText.text(Hd2SpritePack.STRUCTURE_NAMES[i]);
      bits[row] = bit;
      checked[row++] = (saved & bit) != 0;
    }
    AlertDialog.Builder chooser = new AlertDialog.Builder(this).setTitle(PortText.text("Building skins"))
        .setMultiChoiceItems(labels, checked, (dialog, which, on) -> checked[which] = on)
        .setNegativeButton(android.R.string.cancel, null)
        .setPositiveButton(android.R.string.ok, (dialog, which) -> {
          int styles = saved & ~available;
          for (int i = 0; i < count; ++i) if (checked[i]) styles |= bits[i];
          prefs.edit().putInt(Hd2SpritePack.STRUCTURE_SKINS, styles).apply();
          if (game != null) game.graphicsSettingsChanged133();
        });
    if (count < Hd2SpritePack.STRUCTURE_NAMES.length)
      chooser.setNeutralButton(PortText.text("Re-import missing skins"), (dialog, which) -> pickData());
    chooser.show();
  }

  private void showConsoleSkins(LinearLayout panel, RemasteredExtras212 extras) {
    ArrayList<String> names = new ArrayList<>(), keys = new ArrayList<>();
    android.content.SharedPreferences settings = NativePreferences.open(this);
    keys.add(""); names.add(PortText.text("Default"));
    for (ConsoleSkin211 skin : extras.consoleSkins) {
      keys.add(skin.id); names.add(PortText.text(skin.label));
    }
    int selected = Math.max(0, keys.indexOf(settings.getString(ConsoleSkin211.PREFERENCE, "")));
    text(panel, "Console skin", 15, 0xffc5cfeb);
    button(panel, names.get(selected), () -> {
      boolean installed = !extras.installedConsoleSkins.isEmpty() || !extras.consoleSkins.isEmpty();
      if (!canChooseSkins("Console skin", extras, installed, extras.consoleSkins.isEmpty())) return;
      AlertDialog.Builder chooser = new AlertDialog.Builder(this).setTitle(PortText.text("Console skin"))
          .setSingleChoiceItems(names.toArray(new String[0]), selected, (dialog, which) -> {
            settings.edit().putString(ConsoleSkin211.PREFERENCE, keys.get(which)).apply();
            if (game != null) game.graphicsSettingsChanged133();
            dialog.dismiss();
            showHome();
          }).setNegativeButton(PortText.text("Cancel"), null);
      if (extras.installedConsoleSkins.size() < ConsoleSkin211.values().length)
        chooser.setNeutralButton(PortText.text("Re-import missing skins"), (dialog, which) -> pickData());
      chooser.show();
    }).setEnabled(!busy());
  }

  private void showRendererSettings(LinearLayout panel) {
    text(panel, "Renderer", 15, 0xffc5cfeb);
    final android.content.SharedPreferences settings = NativePreferences.open(this);
    RadioGroup renderer = new RadioGroup(this);
    renderer.setOrientation(RadioGroup.HORIZONTAL);
    String[] labels = {"CPU", "GPU"};
    for (int mode = RendererSettings.CPU; mode <= RendererSettings.GPU; mode++) {
      RadioButton choice = new RadioButton(this);
      choice.setId(101 + mode);
      choice.setText(labels[mode]);
      choice.setTextColor(0xffc5cfeb);
      choice.setButtonTintList(ColorStateList.valueOf(0xff9bb8ff));
      choice.setEnabled(!busy());
      renderer.addView(choice, new LinearLayout.LayoutParams(0, -2, 1));
    }
    renderer.check(101 + RendererSettings.read(settings));
    renderer.setOnCheckedChangeListener((group, checked) -> {
      if (busy() || checked < 101 || checked > 102) return;
      int mode = checked - 101;
      if (mode == RendererSettings.read(settings)) return;
      RendererSettings.write(settings, mode);
      if (game != null) game.rendererSettingsChanged();
    });
    panel.addView(renderer);
    text(panel, "Applies to Classic and Remastered graphics.", 13, 0xff8da4cf);
  }

  private void pickInstallationFolder149() {
    if (busy() || !GameDataStorage.available(this)) return;
    Intent pick = new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE);
    pick.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION);
    try { startActivityForResult(pick, PICK_REMASTERED_FOLDER); }
    catch (android.content.ActivityNotFoundException unavailable) {
      notice = "No file picker is available."; showHome();
    }
  }

  private void importRemasteredGraphics(List<Uri> uris, boolean folder) {
    if(busy() || uris.isEmpty())return;
    final List<Uri> selected = new ArrayList<>(uris);
    Runnable begin = () -> beginRemasteredImport140(selected, folder);
    if (game == null) begin.run();
    else game.checkDataMove(allowed -> {
      if (allowed) begin.run();
      else { notice = "Return to the main menu before importing game data."; showHome(); }
    });
  }

  private RemasteredPack.Progress installationProgress145(ArchiveImports.Progress progress) {
    return (message, done, total) -> {
      try { ArchiveImports.check(progress, message, done, total); return true; }
      catch (IOException cancelled) { return false; }
    };
  }

  private RemasteredPack.Result installRemastered145(RemasteredPack.Source source,
                                                       RemasteredPack.Progress progress) throws IOException {
    RemasteredPack.Extractor extractor = (input, output, callback) ->
        NativeBridge.importRemasteredData(input.getAbsolutePath(), output.getAbsolutePath(), callback);
    RemasteredPack.Companion content = (generation, callback) -> RemasteredClassic140.prepare(
        generation, gameDataDir(), id -> {
          ArrayList<String> paths = new ArrayList<>();
          try (BufferedReader reader = new BufferedReader(new InputStreamReader(
              getAssets().open("missions/" + id + "-files.txt"), "UTF-8"))) {
            String line; while ((line = reader.readLine()) != null)
              if (!line.trim().isEmpty()) paths.add(line.trim());
          }
          return paths;
        }, callback);
    RemasteredPack.Result installed = RemasteredPack.install(
        GraphicsStorage207.destination(gameDataDir()), hd2SpriteRoot(), source, extractor,
        directory -> NativeBridge.validateHd2Sprites(directory.getAbsolutePath()), progress, content);
    try {
      GameLocales149.inspectForMenu210(gameDataDir(), Hd2SpritePack.current(hd2SpriteRoot()), getCacheDir());
    } catch (RuntimeException | OutOfMemoryError optionalLanguageCache) {
      // The installation has committed. Opening the language picker can rebuild this inventory.
    }
    return installed;
  }

  private void beginRemasteredImport140(List<Uri> uris, boolean folder) {
    if(busy() || uris.isEmpty())return;
    final GameDataOperation.Lease lease=GameDataOperation.begin(folder ? "Checking StarCraft folder…" : "Preparing Remastered import…");
    if(lease==null)return;
    final ImportDocuments.Grants grants=ImportDocuments.acquire(getContentResolver(),uris);
    remasteredCancelRequested = false;
    remasteredImportActive = true;
    showHome();
    io.execute(() -> {
      String result = folder ? "Import interrupted. Your previous game data is unchanged." : "Import interrupted. Your previous graphics are unchanged.";
      boolean imported = false;
      final long[] lastUpdate = {0};
      RemasteredPack.Progress progress = (message, done, total) -> {
        if (remasteredCancelRequested) return false;
        long now = android.os.SystemClock.uptimeMillis();
        if (now - lastUpdate[0] >= 200 || done == total) {
          lastUpdate[0] = now;
          GameDataOperation.update(lease, message + (total > 0
              ? " " + Math.min(100, done * 100 / total) + "%" : ""));
        }
        return true;
      };
      try {
        if (folder) {
          result=importInstallationFolder199(uris.get(0),progress);
        } else {
          result = installRemastered145(
              RemasteredPack.archiveSource(ImportDocuments.sources(getContentResolver(),uris),archiveWork170()), progress).summary();
        }
        imported = true;
      } catch (IOException | RuntimeException error) {
        result = (folder ? "Import failed: " : "Graphics import failed: ") + error.getMessage();
      } catch (OutOfMemoryError error) {
        result = folder ? "Not enough memory to import game data. Close other apps and try again."
            : "Not enough memory to import graphics. Close other apps and try again.";
      } finally {
        grants.close();
        remasteredImportActive = false;
        log(result);
        GameDataOperation.finish(lease, result);
      }
      final String message = result;
      runOnUiThread(() -> {
        if (isDestroyed()) return;
        notice = message;
        recoverGameData();
        if (dataRecoveryIssue.isEmpty()) refreshLanguage();
        showHome();
      });
    });
  }

  private String importInstallationFolder199(Uri tree,RemasteredPack.Progress progress)throws IOException {
    ArchiveImports.Progress folderProgress=(message,done,total)->progress.update(message,done,total);
    GameFolderDocuments199.Selection selected=GameFolderDocuments199.select(getContentResolver(),tree,folderProgress,
        new File(getNoBackupFilesDir(),"casc-source-view207"));
    if(selected.installation!=null)
      return installRemastered145(selected.installation,progress).summary();
    try(ArchiveImports.Prepared prepared=ArchiveImports.prepareFolder(selected.files,archiveWork170(),
        GameContentImport.LIMITS,GameContentImport::accept,folderProgress)) {
      return installGameContent199(prepared,"Selected folder",folderProgress);
    }
  }

  void hd2Unavailable() {
    runOnUiThread(() -> {
      if (isDestroyed()) return;
      notice = "Could not load Remastered graphics. Using classic graphics. Import the graphics again in App Options.";
      if (optionsVisible) showHome();
      else Toast.makeText(this, notice, Toast.LENGTH_LONG).show();
    });
  }

  void rendererUnavailable(String reason) {
    runOnUiThread(() -> {
      if (isDestroyed()) return;
      notice = reason == null || reason.isEmpty()
          ? "GPU rendering is unavailable on this device. Using CPU rendering."
          : reason;
      if (optionsVisible) showHome();
      else Toast.makeText(this, PortText.text(notice), Toast.LENGTH_LONG).show();
    });
  }

  private android.widget.ListAdapter importChoices149() {
    final String[] titles = {"Installation folder", "Files or archives"};
    final String[] details = {
      "Select the StarCraft folder containing Data and .build.info, or your original MPQ files.",
      "Select MPQ or Install.exe files, or ZIP/RAR archives. For split RARs, select all parts together."
    };
    return new android.widget.ArrayAdapter<String>(this, android.R.layout.simple_list_item_2,
        android.R.id.text1, titles) {
      @Override public android.view.View getView(int position, android.view.View reusable,
                                                android.view.ViewGroup parent) {
        android.view.View row = super.getView(position, reusable, parent);
        TextView title = row.findViewById(android.R.id.text1);
        TextView detail = row.findViewById(android.R.id.text2);
        title.setText(PortText.text(titles[position]));
        title.setTextSize(17); title.setTextColor(0xffdce6ff); title.setSingleLine(false);
        detail.setText(PortText.text(details[position]));
        detail.setTextSize(14); detail.setTextColor(0xffc5cfeb); detail.setSingleLine(false);
        row.setPadding(dp(24), dp(12), dp(24), dp(12));
        return row;
      }
    };
  }

  private void showPlayerStatistics195() {showPlayerStatistics195(null);}

  private void showPlayerStatistics195(String requested) {
    if(busy())return;
    try {
      org.json.JSONObject snapshot=profilePreferences151().read();
      org.json.JSONArray saved=snapshot.getJSONArray("profiles");
      ArrayList<String> names=new ArrayList<>();for(int i=0;i<saved.length();i++)names.add(saved.getString(i));
      if(names.isEmpty()){notice="Create a Player ID in the game menu first.";showHome();return;}
      String profile=requested!=null&&names.contains(requested)?requested:snapshot.getString("profile");
      CampaignProgress campaign=new CampaignProgress(snapshot.getJSONObject("campaign").toString(),names);
      PlayerStatistics195 stats=PlayerStatistics195.read(snapshot.getJSONObject("statistics").toString());
      TextView text=new TextView(this);text.setTextSize(16);text.setTextIsSelectable(true);
      text.setPadding(dp(24),dp(16),dp(24),dp(16));
      text.setText(PlayerStatisticsText195.format(stats.entry(campaign.playerId(profile)),campaign,profile));
      ScrollView scroll=new ScrollView(this);scroll.addView(text);
      AlertDialog.Builder dialog=new AlertDialog.Builder(this)
          .setTitle(PortText.text("Player statistics")+" — "+profile).setView(scroll)
          .setPositiveButton(PortText.text("OK"),null);
      if(names.size()>1)dialog.setNeutralButton(PortText.text("Choose player"),(current,which)->
          new AlertDialog.Builder(this).setTitle(PortText.text("Choose player"))
              .setItems(names.toArray(new String[0]),(picker,index)->showPlayerStatistics195(names.get(index)))
              .setNegativeButton(PortText.text("Cancel"),null).show());
      dialog.show();
    }catch(Exception error){notice="Could not load Player IDs: "+error.getMessage();showHome();}
  }

  private void chooseCampaignUnlock152() {
    if(busy())return;
    try {
      final org.json.JSONObject snapshot=profilePreferences151().read();
      final org.json.JSONArray saved=snapshot.getJSONArray("profiles");
      final ArrayList<String> names=new ArrayList<>();
      for(int i=0;i<saved.length();i++)names.add(saved.getString(i));
      if(names.isEmpty()) {
        notice="Create a Player ID in the game menu first.";showHome();return;
      }
      final CampaignProgress progress=new CampaignProgress(snapshot.getJSONObject("campaign").toString(),names);
      String[] labels=new String[names.size()];
      for(int i=0;i<labels.length;i++)labels[i]=names.get(i)+(progress.unlockAll(names.get(i))?" · "+PortText.text("All missions unlocked"):"");
      new AlertDialog.Builder(this).setTitle(PortText.text("Registry"))
          .setItems(labels,(dialog,index)->{
            final String name=names.get(index);final boolean unlocked=progress.unlockAll(name);
            new AlertDialog.Builder(this).setTitle(name)
                .setMessage(PortText.text(unlocked?"All campaign missions are unlocked for this Player ID.":
                    "Unlock every campaign mission for this Player ID without marking missions completed."))
                .setPositiveButton(PortText.text(unlocked?"Use normal progression":"Unlock all missions"),
                    (confirm,which)->setCampaignUnlock152(name,!unlocked))
                .setNegativeButton(PortText.text("Cancel"),null).show();
          }).setNegativeButton(PortText.text("Cancel"),null).show();
    } catch(Exception error) {
      notice="Could not load Player IDs: "+error.getMessage();showHome();
    }
  }

  private void setCampaignUnlock152(String name,boolean enabled) {
    if(busy())return;
    final Runnable finished=()->{
      if(isDestroyed()||!optionsVisible)return;
      notice=name+" · "+PortText.text(enabled?"All missions unlocked":"Normal mission progression restored");
      showHome();
    };
    if(game!=null) {
      // Mutate the worker-owned profile object too; later victories/settings
      // writes must not overwrite an override changed in App Options.
      game.setCampaignUnlockAll152(name,enabled,finished,error->{
        if(isDestroyed()||!optionsVisible)return;
        notice="Could not update campaign progress: "+error;showHome();
      });
    } else try {
      ProfileBackup151.Preferences preferences=profilePreferences151();
      org.json.JSONObject snapshot=preferences.read();org.json.JSONArray saved=snapshot.getJSONArray("profiles");
      ArrayList<String> names=new ArrayList<>();for(int i=0;i<saved.length();i++)names.add(saved.getString(i));
      CampaignProgress progress=new CampaignProgress(snapshot.getJSONObject("campaign").toString(),names);
      if(progress.playerId(name).isEmpty())throw new IOException("Player ID no longer exists");
      progress.setUnlockAll(name,enabled);
      snapshot.put("campaign",new org.json.JSONObject(progress.serialize()));
      preferences.write(snapshot);finished.run();
    } catch(Exception error) {
      notice="Could not update campaign progress: "+error.getMessage();showHome();
    }
  }

  private ProfileBackup151.Preferences profilePreferences151() {
    final android.content.SharedPreferences prefs=NativePreferences.open(this);
    return new ProfileBackup151.Preferences() {
      public org.json.JSONObject read() throws Exception {
        org.json.JSONArray names=new org.json.JSONArray(prefs.getString("profiles","[\"Player\"]"));
        java.util.ArrayList<String> list=new java.util.ArrayList<>();
        for(int i=0;i<names.length();i++)list.add(names.getString(i));
        String selected=prefs.getString("profile","Player");
        if(!list.contains(selected))selected=list.isEmpty()?"":list.get(0);
        CampaignProgress progress=new CampaignProgress(prefs.getString(CampaignProgress.KEY,""),list);
        PlayerStatistics195 stats=PlayerStatistics195.read(prefs.getString(PlayerStatistics195.KEY,""));
        stats.retain(PlayerStatistics195.owners(progress,list));
        return new org.json.JSONObject().put("profiles",names).put("profile",selected)
          .put("campaign",new org.json.JSONObject(progress.serialize()))
          .put("statistics",new org.json.JSONObject(stats.serialize()));
      }
      public void write(org.json.JSONObject value) throws Exception {
        String statistics=PlayerStatistics195.restored(value,prefs.getString(PlayerStatistics195.KEY,""));
        if(!prefs.edit().putString("profiles",value.getJSONArray("profiles").toString())
            .putString("profile",value.getString("profile"))
            .putString(CampaignProgress.KEY,value.getJSONObject("campaign").toString())
            .putString(PlayerStatistics195.KEY,statistics).commit())
          throw new IOException("Could not save Player IDs");
      }
    };
  }

  private void pickProfile151(boolean importingProfile) {
    if(busy())return;
    Runnable choose=()->{
      if(busy())return;
      Intent pick=new Intent(importingProfile?Intent.ACTION_OPEN_DOCUMENT:Intent.ACTION_CREATE_DOCUMENT);
      pick.addCategory(Intent.CATEGORY_OPENABLE);
      pick.setType(importingProfile?"*/*":"application/zip");
      if(!importingProfile)pick.putExtra(Intent.EXTRA_TITLE,"StarDroid-profile-"+
          new java.text.SimpleDateFormat("yyyyMMdd-HHmm",Locale.ROOT).format(new java.util.Date())+".zip");
      try {startActivityForResult(pick,importingProfile?IMPORT_PROFILE151:EXPORT_PROFILE151);}
      catch(Exception e){notice="Could not open backup picker: "+e.getMessage();showHome();}
    };
    if(game==null)choose.run();
    else game.checkDataMove(allowed->{
      if(isDestroyed())return;
      if(allowed)choose.run();
      else {notice="Return to the main menu before importing or exporting a player backup.";showHome();}
    });
  }

  private void transferProfile151(Uri uri,boolean importingProfile) {
    if(busy())return;
    final GameDataOperation.Lease lease=GameDataOperation.begin(importingProfile?"Importing player backup…":"Exporting player backup…");
    if(lease==null)return;
    final NativeSurface stopped=game;
    if(stopped!=null){stopped.shutdown();game=null;}
    storageSuspendedGame=false;
    final ProfileBackup151.Preferences preferences=profilePreferences151();
    showHome();
    io.execute(()->{
      String message;
      try {
        if(stopped!=null)stopped.awaitShutdown();
        if(importingProfile) {
          try(InputStream in=getContentResolver().openInputStream(uri)) {
            if(in==null)throw new IOException("Cannot open backup");
            ProfileBackup151.importArchive(getFilesDir(),preferences,in);
          }
          message="Player IDs, statistics, campaign progress and saved games imported.";
        } else {
          try(java.io.OutputStream out=getContentResolver().openOutputStream(uri,"wt")) {
            if(out==null)throw new IOException("Cannot open backup destination");
            ProfileBackup151.exportArchive(getFilesDir(),preferences,out);
          }
          message="Player backup exported.";
        }
      } catch(Exception e) {message="Player backup failed: "+e.getMessage();}
      catch(OutOfMemoryError e){message="Not enough memory to process player backup.";}
      GameDataOperation.finish(lease,message);
      final String result=message;
      runOnUiThread(()->{if(!isDestroyed()){notice=result;showHome();}});
    });
  }

  private void pickData() {
    if (busy() || !GameDataStorage.available(this)) return;
    new AlertDialog.Builder(this).setTitle(PortText.text("Import game files"))
        .setAdapter(importChoices149(), (dialog, which) -> {
          if (which == 0) pickInstallationFolder149();
          else if (which == 1) pickFileData149();
        }).setNegativeButton(PortText.text("Cancel"), null).show();
  }

  private void pickFileData149() {
    if(busy()||!GameDataStorage.available(this))return;
    Intent pick = new Intent(Intent.ACTION_OPEN_DOCUMENT);
    pick.setType("*/*");
    pick.addCategory(Intent.CATEGORY_OPENABLE);
    pick.putExtra(Intent.EXTRA_ALLOW_MULTIPLE, true);
    pick.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION);
    try {
      startActivityForResult(pick, PICK_DATA);
    } catch (Exception e) {
      notice = "No file picker is available: " + e.getMessage();
      showHome();
    }
  }

  @Override
  protected void onActivityResult(int request, int result, Intent data) {
    super.onActivityResult(request, result, data);
    if(!launchDataReady199 || !launchRouted199){launchResults199.add(()->handleActivityResult199(request,result,data));return;}
    handleActivityResult199(request,result,data);
  }

  private void handleActivityResult199(int request,int result,Intent data) {
    if(request==IMPORT_PROFILE151||request==EXPORT_PROFILE151) {
      if(result!=RESULT_OK||data==null||data.getData()==null||busy())return;
      final Uri uri=data.getData();
      if(request==IMPORT_PROFILE151) new AlertDialog.Builder(this).setTitle(PortText.text("Import player backup"))
          .setMessage(PortText.text("This replaces all current Player IDs, statistics, campaign progress and saved games. Export them first if you want to keep them."))
          .setPositiveButton(PortText.text("Import"),(dialog,which)->transferProfile151(uri,true))
          .setNegativeButton(PortText.text("Cancel"),null).show();
      else transferProfile151(uri,false);
      return;
    }
    if(request==48 || request==49) {
      NativeNearby owner=nearbyBluetoothRequest;nearbyBluetoothRequest=null;
      if(owner!=null)owner.bluetoothResult(request==49,request==49?result>0:result==RESULT_OK);
      return;
    }
    if (request == PICK_HD2_SPRITES || request == PICK_REMASTERED_FOLDER) {
      if (result == RESULT_OK) {
        if (request == PICK_REMASTERED_FOLDER) {
          Uri tree = data == null ? null : data.getData();
          List<Uri> selected = tree == null ? ImportDocuments.selected(data) : Collections.singletonList(tree);
          if (selected.isEmpty()) {
            notice = "The file picker returned no folder. Select the StarCraft installation folder again.";
            showHome();
          } else importRemasteredGraphics(selected, true);
        } else importGameData145(ImportDocuments.selected(data));
      }
      return;
    }
    if (request == IMPORT_REPLAY) {
      final List<Uri> uris=ImportDocuments.selected(data);
      if(result!=RESULT_OK || uris.isEmpty() || busy())return;
      final GameDataOperation.Lease lease=GameDataOperation.begin("Importing replays…");
      if(lease==null)return;
      final NativeSurface replayView=game;
      replayImportView=replayView;
      final ImportDocuments.Grants grants=ImportDocuments.acquire(getContentResolver(),uris);
      io.execute(()->{
        String message="Replay import interrupted.";
        try {
          message=NativeReplayImport.run(ImportDocuments.sources(getContentResolver(),uris),archiveWork170(),getFilesDir(),
              bytes->NativeBridge.replayInfo(bytes),archiveProgress(lease,replayView)).message();
        } catch(RuntimeException error) {message="Replay import failed: "+error.getMessage();}
        catch(OutOfMemoryError error) {message="Not enough memory to import replays. Close other apps and try again.";}
        finally {grants.close();replayImportView=null;GameDataOperation.finish(lease,message);}
        if(replayView!=null)replayView.replayImported(message);
      });
      return;
    }
    if (request == PICK_REPLAY) {
      final byte[] bytes = pendingReplay;
      final NativeSurface replayView=pendingReplayView;final long replayRequest=pendingReplayRequest;
      pendingReplay = null;pendingReplayView=null;
      if (result == RESULT_OK && data != null && data.getData() != null && bytes != null) {
        final Uri uri = data.getData();
        io.execute(
            () -> {
              try (java.io.OutputStream out = getContentResolver().openOutputStream(uri, "wt")) {
                if (out == null) throw new IOException("Unable to open replay destination");
                out.write(bytes);
                if(replayView!=null)replayView.replayExported(replayRequest,"Replay saved");
              } catch (Exception e) {
                if(replayView!=null)replayView.replayExported(replayRequest,"Replay could not be saved: "+e.getMessage());
              }
            });
      }
      return;
    }
    if (request == PICK_MAP) {
      if(result!=RESULT_OK||data==null)return;
      if(busy()||!GameDataStorage.available(this))return;
      final List<Uri> selected=ImportDocuments.selected(data);
      if(selected.isEmpty())return;
      final GameDataOperation.Lease lease=GameDataOperation.begin("Reading selected maps...");
      if(lease==null)return;
      final long ticket=MapImportState.begin(pendingMapMultiplayer,pendingMapExpansion);
      if(ticket==0){GameDataOperation.finish(lease,"");return;}
      final ImportDocuments.Grants grants=ImportDocuments.acquire(getContentResolver(),selected);
      final List<ArchiveImports.Source> sources=ImportDocuments.sources(getContentResolver(),selected);
      final File cache=archiveWork170(),destination=gameDataDir();
      showMapImportMenu();watchMapImport();
      io.execute(()->{
        try {MapImportTask.run(ticket,lease,sources,cache,destination,
            NativeMapCatalog113.validator(map->NativeBridge.mapScenario(map.getPath())));}
        finally {grants.close();}
        runOnUiThread(()->{if(!isDestroyed())showMapImportMenu();});
      });
      return;
    }
    if (request != PICK_DATA || result != RESULT_OK || data == null || busy() || !GameDataStorage.available(this)) return;
    importGameData145(ImportDocuments.selected(data));
  }

  private void importGameData145(List<Uri> uris) {
    if (busy() || uris.isEmpty() || !GameDataStorage.available(this)) return;
    final List<Uri> selected = new ArrayList<>(uris);
    Runnable begin = () -> beginGameDataImport145(selected);
    if (game == null) begin.run();
    else game.checkDataMove(allowed -> {
      if (allowed) begin.run();
      else { notice = "Return to the main menu before importing game data."; showHome(); }
    });
  }

  private ArchiveImports.Progress cancellableImportProgress149(ArchiveImports.Progress reporting) {
    return (message, done, total) -> !remasteredCancelRequested && reporting.update(message, done, total);
  }

  private void beginGameDataImport145(List<Uri> uris) {
    if (busy() || uris.isEmpty() || !GameDataStorage.available(this)) return;
    final GameDataOperation.Lease lease=GameDataOperation.begin("Importing selected files…");
    if(lease==null)return;
    final ImportDocuments.Grants grants=ImportDocuments.acquire(getContentResolver(),uris);
    importing=true;remasteredImportActive=true;remasteredCancelRequested=false;
    notice="Importing selected files…";showHome();
    io.execute(()->{
      ArrayList<String> results=new ArrayList<>();
      String resultText="Import interrupted.";
      try {
        ArchiveImports.Progress progress=cancellableImportProgress149(archiveProgress(lease,null));
        List<ArchiveImports.Source> sources = ImportDocuments.sources(getContentResolver(), uris);
        boolean metadata = false;
        // Query document names on the import worker, including slow remote providers.
        for (ArchiveImports.Source source : sources)
          metadata |= source.name().equalsIgnoreCase(".build.info");
        if (metadata) {
          // A separately selected .build.info must stay with every RAR volume.
          results.add(installRemastered145(RemasteredPack.archiveSource(sources, archiveWork170()),
              installationProgress145(progress)).summary());
        } else for(ArchiveImports.Group group:ArchiveImports.groups(sources)) {
          ArchiveImports.check(progress,"Importing selected files…",0,0);
          try {results.add(group.name+": "+importContent(group,progress));}
          catch(IOException | RuntimeException error) {results.add(group.name+": "+PortText.text(error.getMessage()));log("Import: "+error.getMessage());}
        }
        resultText=String.join("\n",results);
      } catch(IOException | RuntimeException error) {resultText="Import failed: "+error.getMessage();}
      catch(OutOfMemoryError error) {resultText="Not enough memory to import game data. Close other apps and try again.";}
      finally {grants.close();importing=false;remasteredImportActive=false;GameDataOperation.finish(lease,resultText);}
      final String message=resultText;
      runOnUiThread(()->{if(!isDestroyed()){notice=message;recoverGameData();if(dataRecoveryIssue.isEmpty())refreshLanguage();showHome();}});
    });
  }

  private void startTitle() {
    if(busy())return;
    if (!ready()) {
      showHome();
      return;
    }
    optionsVisible = false;
    refreshDisplayArea();
    root.removeAllViews();
    boolean reopen=storageSuspendedGame&&game!=null;
    if (game == null) {
      try (LaunchTiming205.Span span = LaunchTiming205.span("Activity", "Construct native surface and controls")) {
        game = new NativeSurface(this,launchTitle199!=null);
      }
    } else if(!reopen)game.returnToMain199();
    try (LaunchTiming205.Span span = LaunchTiming205.span("Activity", "Attach render view")) {
      root.addView(game, new FrameLayout.LayoutParams(-1, -1));
    }
    if(reopen) {
      final NativeSurface resuming=game;
      game.reopenStorage(()->{
        if(isDestroyed()||game!=resuming)return;
        if(!GameDataStorage.available(this)){showStorageUnavailable();return;}
        storageSuspendedGame=false;
        if(activityResumed&&!optionsVisible)game.resume();
      },message->{
        if(isDestroyed()||game!=resuming)return;
        notice="Unable to reopen game data: "+message;showHome();
      });
    } else {
      storageSuspendedGame=false;
      try (LaunchTiming205.Span span = LaunchTiming205.span("Activity", "Resume render surface")) {
        game.resume();
      }
    }
    if(launchTitle199==null)game.requestFocus();else launchTitle199.requestFocus();
  }

  private void stopGame() {
    if (game != null) game.suspend();
    optionsVisible = true;
    refreshDisplayArea();
  }

  void requestAppOptions() {
    showHome();
  }

  @Override public boolean dispatchGenericMotionEvent(android.view.MotionEvent event) {
    if(launchTitle199!=null)return true;
    if (!optionsVisible && game != null) {
      if (game.handleDesktopMotion(event)) return true;
      if (game.handleGamepadMotion(event)) return true;
    }
    return super.dispatchGenericMotionEvent(event);
  }

  @Override public boolean dispatchKeyEvent(android.view.KeyEvent event) {
    if(launchTitle199!=null)return launchTitle199.handleKey199(event) || super.dispatchKeyEvent(event);
    if (!optionsVisible && game != null) {
      if (game.handleGamepadKey(event)) return true;
      if (game.handleDesktopKey(event)) return true;
    }
    return super.dispatchKeyEvent(event);
  }

  private void resetPhysicalInput() {
    if (game == null) return;
    game.interruptInput136();
  }

  private void watchInputDevices(boolean watch) {
    if (inputManager == null || inputDevicesRegistered == watch) return;
    if (watch) inputManager.registerInputDeviceListener(inputDevices, null);
    else inputManager.unregisterInputDeviceListener(inputDevices);
    inputDevicesRegistered = watch;
  }

  void requestExit() {
    finish();
  }

  void requestDiagnostics() {
    showDiagnostics();
  }

  void nativeFailure(NativeSurface sender,String message) {
    if(launchClosed199 || game!=sender)return;
    if (game != null) {
      game.shutdown();
      game = null;
    }
    notice = message;
    showHome();
  }

  void pickReplay() {
    if(busy())return;
    Intent pick=new Intent(Intent.ACTION_OPEN_DOCUMENT).setType("*/*").addCategory(Intent.CATEGORY_OPENABLE)
        .putExtra(Intent.EXTRA_ALLOW_MULTIPLE,true)
        .addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION);
    try {startActivityForResult(pick,IMPORT_REPLAY);}
    catch(android.content.ActivityNotFoundException error) {if(game!=null)game.replayImported("No file picker is available.");}
  }

  void recordReplay(byte[] bytes,NativeSurface resultView,long request) {
    if(bytes==null)return;
    io.execute(()->{String result;try{
      String[] header=GameLanguage.decode(NativeBridge.replayInfo(bytes)).split("\\n")[0].split("\\t",-1);
      String label=header.length>3?header[3]:"Replay";
      new NativeReplays(getFilesDir()).save(bytes,label+" "+new java.text.SimpleDateFormat("yyyy-MM-dd HH-mm",Locale.ROOT).format(new java.util.Date()));
      result="Replay saved";
    }catch(Exception e){result="Replay could not be saved: "+e.getMessage();}
    final String notice=result;if(resultView!=null)resultView.replayRecorded(request,notice);
    });
  }

  void saveReplay(byte[] bytes,NativeSurface replayView,long request) {
    if (bytes == null) return;
    pendingReplay = bytes;pendingReplayView=replayView;pendingReplayRequest=request;
    Intent intent =
        new Intent(Intent.ACTION_CREATE_DOCUMENT)
            .setType("application/octet-stream")
            .addCategory(Intent.CATEGORY_OPENABLE)
            .putExtra(Intent.EXTRA_TITLE, "StarDroid-" + System.currentTimeMillis() + ".rep");
    startActivityForResult(intent, PICK_REPLAY);
  }

  void pickNativeMap() {pickNativeMap(false,true);}

  void pickNativeMap(boolean multiplayer,boolean expansion) {
    if(busy()||MapImportState.snapshot()!=null||!GameDataStorage.available(this))return;
    pendingMapMultiplayer=multiplayer;pendingMapExpansion=expansion;
    Intent intent=new Intent(Intent.ACTION_OPEN_DOCUMENT);
    intent.putExtra(Intent.EXTRA_ALLOW_MULTIPLE,true);
    intent.setType("*/*");intent.addCategory(Intent.CATEGORY_OPENABLE);
    intent.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION);
    try {startActivityForResult(intent,PICK_MAP);}
    catch(Exception e) {
      long ticket=MapImportState.begin(multiplayer,expansion);
      MapImportState.finish(ticket,null,"No file picker is available.",0);
      showMapImportMenu();watchMapImport();
    }
  }

  private void watchMapImport() {
    root.removeCallbacks(mapImportRefresh);
    if(MapImportState.snapshot()!=null)root.postDelayed(mapImportRefresh,250);
  }

  private void showMapImportMenu() {
    MapImportState.Snapshot state=MapImportState.snapshot();
    if(state==null||isDestroyed())return;
    if(!importsCurrent160()){requestRequiredImport160();return;}
    if(!GameDataStorage.available(this)){showStorageUnavailable();return;}
    if(game==null)game=new NativeSurface(this,launchTitle199!=null);
    boolean show=optionsVisible||game.getParent()!=root;
    if(show) {
      root.removeCallbacks(operationRefresh);waitingForDataOperation=false;
      optionsVisible=false;refreshDisplayArea();root.removeAllViews();
      root.addView(game,new FrameLayout.LayoutParams(-1,-1));
    }
    game.mapImportChanged(state);
    if(activityResumed&&show)game.resume();
    if(show){if(launchTitle199==null)game.requestFocus();else launchTitle199.requestFocus();}
  }

  private String diagnostics() {
    StringBuilder b = new StringBuilder("StarDroid " + BuildConfig.VERSION_NAME
        + " Native (" + BuildConfig.VERSION_CODE + ")\n");
    b.append(Build.MANUFACTURER)
        .append(' ')
        .append(Build.MODEL)
        .append(" · Android ")
        .append(Build.VERSION.RELEASE)
        .append(" / API ")
        .append(Build.VERSION.SDK_INT)
        .append('\n');
    b.append(game == null ? "Native engine not started" : game.diagnostics()).append('\n');
    b.append(launchTiming205.report());
    b.append(AppDiagnostics.summary(this));
    b.append("Game data storage: ").append(gameDataDir()).append("; available=").append(GameDataStorage.available(this)).append('\n');
    for (String name : MPQS)
      b.append(name).append(": ").append(new File(dataDir(), name).length()).append(" bytes\n");
    synchronized (this) {
      for (String line : logs) b.append(line).append('\n');
    }
    b.append(
        "\n"
            + "Put together by ToadWarrior.\n"
            + "OpenBW contributors; heiner/openbw.\n"
            + "Smacker decoding: libsmacker, LGPL 2.1+.\n"
            + "Weave: Alexandre Coderre-Chabot, CC BY 4.0.\n"
            + "Original game data is imported locally and is not bundled.\n");
    return b.toString();
  }

  private void showDiagnostics() {
    TextView body = new TextView(this);
    body.setText(diagnostics());
    if (game != null) game.requestDiagnosticsRefresh136();
    body.setTextSize(12);
    body.setPadding(dp(16), dp(12), dp(16), dp(12));
    body.setTextIsSelectable(true);
    ScrollView scroll = new ScrollView(this);
    scroll.addView(body);
    AlertDialog dialog = new AlertDialog.Builder(this)
        .setTitle(PortText.text("Diagnostics / credits"))
        .setView(scroll)
        .setPositiveButton(
            PortText.text("Copy"),
            (d, w) -> {
              ((ClipboardManager) getSystemService(CLIPBOARD_SERVICE))
                  .setPrimaryClip(ClipData.newPlainText("StarDroid diagnostics", diagnostics()));
              Toast.makeText(this, PortText.text("Diagnostics copied"), Toast.LENGTH_SHORT).show();
            })
        .setNegativeButton(PortText.text("Close"), null)
        .create();
    Runnable refresh = new Runnable() {
      @Override public void run() {
        if (!dialog.isShowing() || isDestroyed()) return;
        if (game != null) game.requestDiagnosticsRefresh136();
        body.setText(diagnostics());
        body.postDelayed(this, 1000);
      }
    };
    dialog.setOnDismissListener(ignored -> body.removeCallbacks(refresh));
    dialog.show();
    body.postDelayed(refresh, 150);
  }

  @Override
  public void onBackPressed() {
    if(launchTitle199!=null){super.onBackPressed();return;}
    if (!optionsVisible && game != null) game.back();
    else if (!busy()) {
      if (ready()) startTitle();
      else super.onBackPressed();
    }
  }

  private void fullscreen() {
    if (Build.VERSION.SDK_INT >= 28) {
      WindowManager.LayoutParams attributes = getWindow().getAttributes();
      attributes.layoutInDisplayCutoutMode = Build.VERSION.SDK_INT >= 30
          ? WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_ALWAYS
          : WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
      getWindow().setAttributes(attributes);
    }
    if (Build.VERSION.SDK_INT >= 30) {
      getWindow().setDecorFitsSystemWindows(false);
      WindowInsetsController c = getWindow().getInsetsController();
      if (c != null) {
        c.hide(WindowInsets.Type.systemBars());
        c.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
      }
    } else getWindow().getDecorView().setSystemUiVisibility(5894);
  }

  void refreshDisplayArea() {
    fullscreen();
    if (root != null) root.requestApplyInsets();
  }

  @Override
  public void onWindowFocusChanged(boolean focus) {
    super.onWindowFocusChanged(focus);
    if (focus) fullscreen();
    else resetPhysicalInput();
  }

  @Override
  protected void onPause() {
    activityResumed = false;
    if(launchTitle199!=null)launchTitle199.foreground202(false);
    launchMusic201.foreground(false);
    root.removeCallbacks(mapImportRefresh);
    watchInputDevices(false);
    AppDiagnostics.foreground(false);
    if (game != null) game.suspend();
    super.onPause();
  }

  @Override
  protected void onResume() {
    super.onResume();
    activityResumed = true;
    if(launchTitle199!=null)launchTitle199.foreground202(true);
    launchMusic201.foreground(true);
    watchInputDevices(true);
    AppDiagnostics.foreground(true);
    if(!launchRouted199){routeLaunch199();fullscreen();return;}
    if(MapImportState.snapshot()!=null && ready()) {showMapImportMenu();watchMapImport();if(game!=null&&!optionsVisible)game.resume();}
    else if(busy()) {
      if(game!=null&&game==replayImportView&&!optionsVisible)game.resume();
      else showHome();
    }
    else if (!GameDataStorage.available(this))showStorageUnavailable();
    else if (!importsCurrent160())showHome();
    else if (game != null && !optionsVisible && !storageSuspendedGame) game.resume();
    else if (optionsVisible) showHome();
    fullscreen();
  }

  @Override protected void onSaveInstanceState(Bundle state) {
    state.putBoolean("launch-consumed199",launchTitle199==null || skipLaunchTap199);
    state.putBoolean("launch-options199",optionsVisible);
    rememberOptionsPosition();
    state.putInt("options-scroll-y", optionsScrollY);
    state.putBoolean("map-import-multiplayer",pendingMapMultiplayer);
    state.putBoolean("map-import-expansion",pendingMapExpansion);
    super.onSaveInstanceState(state);
  }

  @Override
  protected void onDestroy() {
    launchClosed199=true;
    launchMusic201.close();
    launchResults199.clear();
    if(launchTitle199!=null)launchTitle199.releaseArtwork();
    if (importPrompt160 != null) importPrompt160.dismiss();
    if (releaseUpdates != null) releaseUpdates.destroy();
    watchInputDevices(false);
    unregisterReceiver(storageReceiver);
    root.removeCallbacks(operationRefresh);
    root.removeCallbacks(mapImportRefresh);
    if (game != null) game.shutdown();
    io.shutdown();
    super.onDestroy();
  }

  @Override
  public void onTrimMemory(int level) {
    AppDiagnostics.memoryPressure(level);
    if (game != null && level >= android.content.ComponentCallbacks2.TRIM_MEMORY_RUNNING_LOW)
      game.trimGraphicsMemory133();
    super.onTrimMemory(level);
  }

  @Override
  public void onLowMemory() {
    AppDiagnostics.memoryPressure(android.content.ComponentCallbacks2.TRIM_MEMORY_COMPLETE);
    if (game != null) game.trimGraphicsMemory133();
    super.onLowMemory();
  }
}
