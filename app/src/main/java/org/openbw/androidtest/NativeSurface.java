package org.openbw.androidtest;

import org.openbw.androidtest.scrprovider.LobbyResolution201;
import android.content.*;
import android.graphics.*;
import android.os.*;
import android.view.*;
import java.io.*;
import java.nio.charset.Charset;
import java.util.*;
import java.util.concurrent.ConcurrentLinkedQueue;
import org.json.*;

/** One native render worker; Android vsync schedules frames, no browser runtime. */
final class NativeSurface extends SurfaceView
    implements SurfaceHolder.Callback, Choreographer.FrameCallback {
  private final MainActivity activity;
  private final File files, gameFiles, cache, archiveCache210;
  private final SharedPreferences prefs;
  private String activeHd2Directory;
  private String preparedHd2Directory = "";
  private ConsoleSkin211 selectedConsoleSkin;
  private int preparedStructureStyles;
  private boolean battlefieldSpritesPending204;
  private boolean showGraphicsSwitch, graphicsSwitchDragging, graphicsSwitchPreview, enhancedEffects = true;
  private boolean hdBloom204;
  private int rendererMode = RendererSettings.CPU;
  private GpuPresenter132 presenter132;
  private LegacyCanvas132 legacyCanvas132;
  private boolean legacySurface132, gpuFrame132;
  private int surfaceEpoch132, presenterEpoch132 = -1, renderedEpoch132 = -1;
  private final ControlSettings controls = new ControlSettings();
  private final GamepadControls gamepad = new GamepadControls();
  private final GamepadClick143 padClicks143 = new GamepadClick143();
  private final GamepadOverlay padOverlay = new GamepadOverlay();
  private boolean padOverlayClick, padWheelPlacement;
  private final DesktopSettings desktopSettings = new DesktopSettings();
  private final HashMap<Integer,Integer> gamepadHeld = new HashMap<Integer,Integer>();
  private float padX=320,padY=200,padPointerX,padPointerY,padCameraX,padCameraY,padHatX,padHatY;
  private boolean padActive,padPrecision,padNativeDrag,padTouchDrag;
  private int padDevice=-1,padGroup=1;
  private long padClickAt;
  private Bitmap padCursor;
  private Bitmap[] padArrows;
  private int[] padArrowX,padArrowY;
  private boolean padArrowChecked;
  private String padDragPage="",padDragModal="";
  private String gamepadReturnModal="";
  private int gamepadBinding;
  private final Object gate = new Object();
  private final Object surfaceGate = new Object();
  private final ConcurrentLinkedQueue<Runnable> tasks = new ConcurrentLinkedQueue<Runnable>();
  private volatile boolean running = true, surface = false, foreground = true;
  private volatile long requested = 0;
  private volatile int physicalWidth = 640, physicalHeight = 480;
  private Thread worker;
  private NativeAudio audio;
  private NativeArt art;
  private NativeGlue glue;
  private NativeHud hud;
  private String activeInterfaceDirectory = "";
  private NativeCampaign campaign;
  private JSONArray missions;
  private JSONObject commandMaps, currentMission;
  private Bitmap world;
  private int worldWidth, worldHeight;
  // Updated from the actual hardware Canvas before a mission normally starts.
  private int maxBitmapWidth = 2048, maxBitmapHeight = 2048;
  private Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
  private int lobbyColorSlot=-1;
  private boolean lobbyColorRoom;
  private ScrLanClient200 lobbyColorPc;
  private float lobbyColorX,lobbyColorY;
  private MatchSetup lobbyColorSetup;
  private int[] lobbyColors;
  private String page = "loading", modal = "", failure = "", hint = "", nextScenario = "";
  private String activeMapName112="";
  private Diplomacy151 diplomacy151;
  private boolean gameModalPauses151(){return !modal.isEmpty()&&!modal.equals("diplomacy151")&&!modal.equals("observer-stats159");}
  private boolean expansion = false,
      wide = false, overCamera = false,
      instant = false,
      activeGame = false;
  private float zoom = 1, effects = .5f, music = .25f;
  private ZoomPolicy196 zoomRange = new ZoomPolicy196(50, 300);
  private boolean showSubtitles = true;
  private boolean muted, oneShotSelect, nearbyDefenders = true;
  private String selectedProfile = "Player";
  private final ArrayList<String> profiles = new ArrayList<String>();
  private final CampaignProgress campaignProgress;
  private PlayerStatistics195 playerStatistics195;
  private PlayerStatistics195.Session statisticsSession195;
  private String campaignProfile = "";
  private final NativeReplays replays;
  private List<File> replayFiles=Collections.emptyList();
  private final List<Integer> replayPlayers=new ArrayList<Integer>();
  private final List<Integer> replayRaces=new ArrayList<Integer>();
  private final Map<Integer,String> replayNames=new HashMap<Integer,String>();
  private boolean replayMapSettings;
  private int replayRecordedPlayer;
  private File selectedReplay,playingReplay;
  private Bitmap replayThumbnail;
  private boolean replayPreviewUnavailable;
  private String replayDetails="",replayNotice="";
  private final Object replayImportProgressLock=new Object();
  private String pendingReplayImportProgress="";
  private boolean replayImportProgressQueued,replayImportProgressShown;
  private float replayOffset;
  private boolean replayGame,replayExpansion,replayReturnExpansion,replayValid;
  private int replayControlRevision100=-1;
  private boolean replaySeeking;
  private long replaySaveRequest;
  private NativeResults replaySaveScreen;
  private long replayBrowserGeneration;
  private Runnable replayAcknowledgement;
  private NativeArt.Font replayLargeSource,replaySmallSource,replayLargeGreen,replaySmallGreen;
  private double speed = 42;
  private double matchMs225, recordedFrameMs225=42;
  private int timedFrame225;
  private void updateClock225() {
    int frame = Math.max(0, NativeBridge.value(8,0));
    double interval = replayGame ? recordedFrameMs225 : speed;
    if (frame < timedFrame225 || replayGame) matchMs225 = frame * interval;
    else matchMs225 += (frame - timedFrame225) * interval;
    timedFrame225 = frame;
  }
  private Runnable pendingScreen;
  private boolean slideLocked;
  private int chosenMission = -1, profileScroll;
  private float missionOffset, profileOffset, listVelocity, listStart;
  private final RectF missionViewport = new RectF(), profileViewport = new RectF();
  private String scrollingList = "";
  private long listMoveTime;
  private RoomMatch nearby;
  private boolean networkStats;
  private boolean nearbyWifi=true,ordinaryLan198;
  private String roomPassword198="";private float roomOffset199;
  private String nearbyTransport="";
  private volatile String lastNetworkDiagnostics="No multiplayer session";
  private volatile NativeNearby nearbyRadio;
  private int nearbyGeneration;
  private ScrLanClient200 scrClient200;
  private RemasteredMdns200.Room scrSelected200,scrMatch200;
  private File scrMap200;
  private ScrLanPeer200.LobbyView scrLobby202;
  private final String[] scrGameNames202=new String[8];
  private final ArrayList<String> scrLobbyChat202=new ArrayList<>();
  private final ArrayList<GameChat203.Line> scrGameChat202=new ArrayList<>();
  private final NativeArt.Font[] playerNameFaces203=new NativeArt.Font[8];
  private final int[] playerNameColors203=new int[8];
  private NativeArt.Font chatBaseFont203;
  private double scrChatUntil202;
  private Thread scrScan200;
  private int scrLookup200,scrSlot200=-1,scrHostSlot201=-1;
  private String scrStatus200="";
  private String nearbyStatus="Host or join a game. Keep Bluetooth and Wi-Fi on.";
  private final Set<String> observerOnlyRooms204=new HashSet<>();
  private final LinkedHashMap<String,String> nearbyGames=new LinkedHashMap<String,String>();
  private File customMap, activeMapSource;
  private int campaignAudioBinding193;
  private List<File> customMaps = new ArrayList<File>();
  private List<NativeMapCatalog113.Entry> mapCatalog113=Collections.emptyList();
  private int mapFilter113,mapSort113;
  private boolean mapCatalogBusy113;
  private String mapCatalogStatus113="";
  private NativeMapCatalog113.DeleteRequest mapDelete113;
  private float mapOffset;
  private float mapDetailsOffset;
  private List<String> mapDetailsLines=Collections.emptyList();
  private NativeArt.Font mapDetailsFont;
  private String mapDetailsText,mapDetailsWarning="";
  private int mapDetailsLineHeight=16,mapDetailsTextWidth;
  private final RectF mapViewport=new RectF(60,130,328,240);
  private final NativeMapPreview mapPreviews=new NativeMapPreview();
  private Bitmap mapThumbnail;
  private String mapPreviewError="";
  private MatchSetup customSetup=new MatchSetup(false),nearbySetup=new MatchSetup(true);
  private boolean multiplayerSetup,nearbyExpansion=true,multiplayerSaves,nearbyResuming;
  private volatile boolean multiplayerGame;
  private byte[] nearbyResume;
  private String nearbyStage="connection",selectedNearby="";
  private int movingSlot=-1;
  private volatile boolean chatEditing,profileEditing;
  private String profileDraft="",profileDelete="";
  private final android.text.SpannableStringBuilder profileInput=new android.text.SpannableStringBuilder();
  private NativeTextInput192 textInput192;
  private final EditorField198 editorField198=new EditorField198();
  private EditorState198 profileState198=new EditorState198("",0,0,-1,-1,-1,-1),chatState198=profileState198;
  private EditorState198.History profileHistory198=new EditorState198.History(),chatHistory198=new EditorState198.History();
  private volatile int textInputEpoch192, textSession192;
  private int keyboardRequestEpoch192;
  private boolean keyboardWanted192;
  private Runnable keyboardShow192;
  private String chatDraft="";
  private final android.text.SpannableStringBuilder chatInput=new android.text.SpannableStringBuilder();

  private String mapImportStatus = "";
  private final JSONObject[] savedSlots = new JSONObject[NativeSaves.SLOTS];
  private final String[] savedSlotErrors = new String[NativeSaves.SLOTS];
  private int pendingSaveSlot;
  private String saveMode = "load", saveMessage = "";
  private String customName = "Weave", customDescription = "", customTileset = "Desert";
  private int customWidth = 64, customHeight = 64, customStarts = 4;
  private NativeMapInfo customMapInfo;
  private byte[] customMapScenario107;
  private File inspectedMap107;
  private int customMapProfile171;
  private MatchSetup matchOptionsSetup113;
  private boolean matchOptionsRoom113;
  private MatchSetup eudOptionsSetup107;
  private boolean eudOptionsRoom107;
  private String eudOptionsReturn107="";
  private int customRace = 1, customBotSlot = 1;
  private int resourcePercent = 100, commandPercent = 100, groupPercent = 100, descriptionPercent = 100, touchPercent = 100;
  private boolean largeGroupIcons;
  private boolean smoothGraphics;
  private Bitmap titleArtwork;
  private int opponentRace = 1; // Zerg, Terran or Protoss.
  private int terranAiLevel = 2;
  private int fps = 60,
      logicalWidth = 640,
      missionRace = 1,
      missionCode = 0,
      listRace = 1,
      listScroll = 0;
  private double clock = 0, lastTime = 0, accumulator = 0, hintUntil = 0;
  private int hintSupplyRace = -1;
  private int lastOutcome = 0, errorSeq = -1, musicIndex = 0;
  private String leaderboardWire="";
  private UmsLeaderboard leaderboard;
  private NativeHud leaderboardHud;
  private NativeArt.Dialog leaderboardLayout;
  private final int[] leaderboardColors=new int[12];
  private String commandError = "";
  private double commandErrorUntil;
  private String musicPhase = "", currentMusicPath = "";
  private boolean currentMusicExpansion,radioFreeZerg223,radioUnreadable262;
  private int soundFlags223=7;
  private int musicMissionCode;
  private int musicThemeBoundary;
  private final HashMap<String, Integer> musicThemeStarts = new HashMap<String, Integer>();
  private final HashMap<String, Boolean> separateMusicThemes140 = new HashMap<>();
  private final ArrayList<Button> buttons = new ArrayList<Button>();
  private final ArrayList<JSONObject> visibleMissions = new ArrayList<JSONObject>();
  private final ArrayList<NativePortrait> briefMovies = new ArrayList<NativePortrait>();
  private final ArrayList<StoryPage> story = new ArrayList<StoryPage>();
  private RemasteredStory remasteredStory;
  private Runnable storyContinuation;
  private int storyIndex = 0;
  private double storyTime = 0;
  private NativeResults results;
  private NativeArt.Movie cinematic;
  private CinematicSubtitles150 cinematicSubtitles150 = CinematicSubtitles150.EMPTY;
  private double cinematicStart;
  private Runnable cinematicDone;
  private final Set<String> availableMovies = new HashSet<String>();
  private final Set<String> availableSmkMovies144 = new HashSet<String>();
  private final String[] tips = InterfaceTips.keys();
  private int tipIndex;
  private boolean startupTips;
  private long renderedFrames = 0;
  private double totalRenderMs = 0, maxRenderMs = 0;
  private long diagnosticsAt,diagnosticsFrames;
  private double drawWindowMs,frameWindowMs,displayFps,drawMs,frameMs;
  private boolean showFpsOverlay161;
  private final FpsOverlay161 fpsOverlay161 = new FpsOverlay161();
  private volatile String diagnostics = "Native renderer starting";
  private final MenuHotkeys menuHotkeys=new MenuHotkeys();
  private final MenuHotkeys backgroundMenuHotkeys=new MenuHotkeys();
  private final ArrayList<MenuCaption> menuCaptions=new ArrayList<>();
  private boolean menuBehindModal;

  private static final class MenuCaption {
    final Button button;
    final MenuHotkeys.Entry entry;
    final java.util.function.Consumer<String> draw;
    final boolean highlight, navigation;
    MenuCaption(Button button,MenuHotkeys.Entry entry,boolean highlight,boolean navigation,java.util.function.Consumer<String> draw){
      this.button=button;this.entry=entry;this.highlight=highlight;this.navigation=navigation;this.draw=draw;
    }
  }

  private static final class Button {
    RectF rect;
    Runnable action, longAction;
    boolean enabled,vertical,placementButton,controlGroup,graphicsSwitch;
    int controlGroupIndex192=-1;
    int key;
    String page, modal;
    java.util.function.Consumer<Float> slider;

    Button(RectF r, Runnable a, boolean e) {
      rect = r;
      action = a;
      enabled = e;
    }
  }

  private static final class StoryPage {
    Bitmap background;
    NativeArt.Font font;
    NativeArt.PCX sourceBackground;
    NativeArt.Font sourceFont;
    String backgroundPath;
    String text;
    int duration = 5000;
    boolean lower;
    StoryLayout layout;
    RemasteredStory.Caption caption137;
    CarbotTheater148 theater148;
  }

  private boolean launchFramePending199, launchCover199;
  private long rendererDispatch206;
  private boolean cinematicCatalogPending206;
  private static final String MENU_PRESS = "mousedown2";

  void revealLaunch199(boolean userActivated) {
    enqueue(() -> {
      if(!launchCover199)return;
      launchCover199=false;
      lastTime=0;
      if(userActivated && foreground && page.equals("main"))sfx(MENU_PRESS);
    });
  }

  NativeSurface(MainActivity a,boolean initialLaunch) {
    super(a);
    launchCover199=launchFramePending199=initialLaunch;
    activity = a;
    files = a.getFilesDir();
    gameFiles = a.gameDataDir();
    replays = new NativeReplays(files);
    cache = new File(a.getCacheDir(), "native-mpq");
    archiveCache210 = a.engineCacheDirectory210();
    prefs = NativePreferences.open(a);
    rendererMode = RendererSettings.read(prefs);
    controls.load(prefs);
    // One-time migration; later device control presets cannot change match rules.
    if(!prefs.contains("custom-match-options113"))prefs.edit().putInt("custom-match-options113",
        MatchSetup.migrateLarvaPreferences113(controls.originalLarvae,controls.singleLarvaMorph)).apply();
    gamepad.load(prefs);
    desktopSettings.load(prefs);
    fps = prefs.getInt("fps", 60);
    showFpsOverlay161 = prefs.getBoolean(FpsOverlay161.KEY, false);
    resourcePercent = ControlSettings.clamp(prefs.getInt("resource-percent", 100), 100, 150);
    commandPercent = ControlSettings.clamp(prefs.getInt("command-percent", 100), 100, 120);
    groupPercent = ControlSettings.clamp(prefs.getInt("group-percent", commandPercent), 75, 150);
    largeGroupIcons = prefs.getBoolean("large-group-icons", false);
    showGraphicsSwitch = prefs.getBoolean("show-graphics-switch", false);
    descriptionPercent = ControlSettings.clamp(prefs.getInt("description-percent", 100), 100, 150);
    touchPercent = ControlSettings.clamp(prefs.getInt("touch-percent", 100), 100, 150);
    speed = prefs.getFloat("frame-ms", prefs.getInt("speed", 42));
    loadAudioSettings();
    nearbyDefenders = prefs.getBoolean("nearby-defenders", true);
    networkStats = prefs.getBoolean("network-stats", false);
    expansion = prefs.getBoolean("expansion", false);
    selectedProfile = prefs.getString("profile", "Player");
    try {
      JSONArray saved = new JSONArray(prefs.getString("profiles", "[\"Player\"]"));
      for (int i = 0; i < Math.min(32, saved.length()); i++) profiles.add(saved.getString(i));
    } catch (Exception ignored) { profiles.add("Player"); }
    if (!profiles.contains(selectedProfile)) selectedProfile = profiles.isEmpty() ? "" : profiles.get(0);
    campaignProgress = new CampaignProgress(prefs.getString(CampaignProgress.KEY, ""), profiles);
    saveCampaignProgress();
    try {playerStatistics195=PlayerStatistics195.read(prefs.getString(PlayerStatistics195.KEY,""));}
    catch(Exception invalid){android.util.Log.e("StarDroid","Could not read player statistics; existing data preserved",invalid);}
    wide = prefs.getBoolean("wide", false);
    overCamera = prefs.getBoolean("wide-over-camera", false);
    Map<String, ?> savedZoomSettings = prefs.getAll();
    zoomRange = ZoomPolicy196.fromPreferences(savedZoomSettings);
    Object savedZoom = savedZoomSettings.get("zoom");
    zoom = zoomRange.limit(savedZoom instanceof Number ? ((Number) savedZoom).floatValue() : 1);
    // Retire the legacy switch once; equal bounds preserve a previously fixed view.
    prefs.edit().putInt(ZoomPolicy196.MIN_KEY, zoomRange.minimumPercent)
        .putInt(ZoomPolicy196.MAX_KEY, zoomRange.maximumPercent).putFloat("zoom", zoom)
        .remove("allow-zoom").remove("zoom-out").apply();
    getHolder().addCallback(this);
    setFocusableInTouchMode(true);
    setKeepScreenOn(true);
    for (int i = 0; i < 4; i++) briefMovies.add(null);
    worker =
        new Thread(
            null,
            () -> {
              // A replacement Activity waits for the previous engine to release JNI state.
              synchronized (NativeSurface.class) {
                loop();
              }
            },
            "StarDroid native renderer",
            8L * 1024 * 1024);
    if (initialLaunch) rendererDispatch206 = LaunchTiming205.begin("Renderer", "Dispatch worker and acquire engine lock");
    worker.start();
    Choreographer.getInstance().postFrameCallback(this);
  }

  void enqueue(Runnable r) {
    tasks.add(r);
    synchronized (gate) {
      gate.notifyAll();
    }
  }

  void setCampaignUnlockAll152(String profile,boolean enabled,Runnable done,java.util.function.Consumer<String> failed) {
    if(!running) {activity.runOnUiThread(()->failed.accept("Game is closing"));return;}
    enqueue(()->{
      try {
        if(!running)throw new IOException("Game is closing");
        if(GameDataOperation.busy())throw new IOException("Wait for the current import or export to finish");
        if(campaignProgress.playerId(profile).isEmpty())throw new IOException("Player ID no longer exists");
        final String previous=campaignProgress.serialize();
        final boolean old=campaignProgress.unlockAll(profile);
        if(campaignProgress.setUnlockAll(profile,enabled)) {
          try {
            if(!prefs.edit().putString(CampaignProgress.KEY,campaignProgress.serialize()).commit())
              throw new IOException("Could not save campaign progress");
          } catch(Exception writeFailure) {
            campaignProgress.setUnlockAll(profile,old);
            try {prefs.edit().putString(CampaignProgress.KEY,previous).commit();}catch(Exception ignored){}
            throw writeFailure;
          }
        }
        if(modal.equals("missions"))missionList(listRace);
        if(done!=null)activity.runOnUiThread(done);
      } catch(Exception error) {
        activity.runOnUiThread(()->failed.accept(error.getMessage()));
      }
    });
  }

  private void loadGraphicsSettings() {
    smoothGraphics = prefs.getBoolean("smooth-graphics", true);
    NativeArt.setSmoothGraphics(smoothGraphics);
    hdBloom204=prefs.getBoolean("hd-emissive-bloom",false);
    NativeBridge.setRemasteredBloom204(hdBloom204);
    enhancedEffects = prefs.getBoolean("remastered-effects", true);
    NativeBridge.setRemasteredEffects(enhancedEffects);
    // Rendering optimizations are automatic. Retire only the obsolete test
    // preferences; normal video, FPS and profile settings keep their values.
    if (prefs.contains("render-optimization-test162") || prefs.contains("lighting-optimization-test163"))
      prefs.edit().remove("render-optimization-test162").remove("lighting-optimization-test163").apply();
  }

  void rendererSettingsChanged() {
    enqueue(() -> setRendererMode(RendererSettings.read(prefs)));
  }

  static final String ORDER_LINES = "order-lines";

  private void applyOrderLines() {
    NativeBridge.command(19, prefs.getBoolean(ORDER_LINES, false) ? 1 : 0, 0, 0, 0);
  }

  void setOrderLines(boolean enabled) {
    prefs.edit().putBoolean(ORDER_LINES, enabled).apply();
    if (Thread.currentThread() == worker) applyOrderLines();
    else enqueue(this::applyOrderLines);
  }

  void setFpsOverlayEnabled161(boolean enabled) {
    // Persist immediately so an Activity recreation sees the latest selection.
    // The render worker alone owns the meter and displayed state.
    prefs.edit().putBoolean(FpsOverlay161.KEY, enabled).apply();
    enqueue(() -> {
      showFpsOverlay161 = enabled;
      fpsOverlay161.counter.reset();
    });
  }

  private boolean fpsOverlayVisible161() {
    return showFpsOverlay161 && activeGame && page.equals("game")
        && lastOutcome == 0 && modal.isEmpty() && !chatEditing;
  }

  private void presentedFrame161() {
    if(launchFramePending199) {
      launchFramePending199=false;
      activity.runOnUiThread(()->activity.launchMenuPresented199(this));
    }
    boolean active = fpsOverlayVisible161();
    fpsOverlay161.counter.setActive(active);
    if (active) fpsOverlay161.counter.presented(System.nanoTime());
  }

  private void drawFpsOverlay161(Canvas c) {
    boolean visible = fpsOverlayVisible161() && hud != null;
    fpsOverlay161.counter.setActive(visible);
    if (!visible) return;
    fpsOverlay161.drawAtTopCenter(c, logicalWidth);
  }

  private void setRendererMode(int mode) {
    rendererMode = RendererSettings.normalize(mode);
    RendererSettings.write(prefs, rendererMode);
    gpuFrame132 = false;
    synchronized (surfaceGate) {
      if (rendererMode == RendererSettings.CPU && surface && presenter132 != null
          && presenterEpoch132 == surfaceEpoch132) {
        try { presenter132.releaseWorld(); }
        catch (RuntimeException | OutOfMemoryError error) {
          AppDiagnostics.recordFailure("GPU renderer cleanup", error);
          closePresenter132();
          legacySurface132 = true;
        }
      }
      if (rendererMode == RendererSettings.GPU && legacySurface132 && surface
          && presenterEpoch132 == surfaceEpoch132)
        rendererFailure132("The current display surface cannot use EGL.");
    }
  }

  private void rendererFailure132(String reason) {
    gpuFrame132 = false;
    if (rendererMode != RendererSettings.GPU) return;
    rendererMode = RendererSettings.CPU;
    RendererSettings.write(prefs, rendererMode);
    AppDiagnostics.recordFailure("GPU renderer", new IllegalStateException(reason));
    activity.rendererUnavailable("GPU rendering is unavailable on this device. Using CPU rendering.");
  }

  private void renderWorld132(Bitmap target, int steps, double time) {
    // Queued input can render between vsyncs. Surface destruction waits for
    // this same gate, and only this worker owns the current EGL context.
    synchronized (surfaceGate) {
      gpuFrame132 = false;
      renderedEpoch132 = surfaceEpoch132;
      if (rendererMode == RendererSettings.GPU && surface
          && presenter132 != null && presenterEpoch132 == surfaceEpoch132) {
        try {
          presenter132.makeCurrent();
        } catch (RuntimeException | OutOfMemoryError error) {
          // Context restoration failed before the native frame entry point;
          // these simulation steps have not run yet.
          AppDiagnostics.recordFailure("GPU display activation", error);
          closePresenter132();
          legacySurface132 = true;
          rendererFailure132(error.toString());
          NativeBridge.frame(target, steps, time);
          return;
        }
        gpuFrame132 = GpuPresenter132.frame(steps, time);
        if (gpuFrame132) return;
        // The GPU entry point has already advanced simulation. A renderer
        // failure must never advance it again when producing the CPU frame.
        String reason = GpuPresenter132.takeRendererError();
        if (reason != null && !reason.isEmpty()) rendererFailure132(reason);
        NativeBridge.frame(target, 0, time);
      } else {
        NativeBridge.frame(target, steps, time);
      }
    }
  }

  private boolean gpuWorldVisible132() {
    return gpuFrame132 && rendererMode == RendererSettings.GPU
        && surface && presenter132 != null && presenterEpoch132 == surfaceEpoch132
        && activeGame && page.equals("game");
  }

  private void closePresenter132() {
    GpuPresenter132 previous = presenter132;
    presenter132 = null;
    gpuFrame132 = false;
    if (previous != null) {
      try { previous.close(); }
      catch (RuntimeException | OutOfMemoryError error) {
        AppDiagnostics.recordFailure("GPU display cleanup", error);
      }
    }
    LegacyCanvas132 legacy = legacyCanvas132;
    legacyCanvas132 = null;
    if (legacy != null) {
      try { legacy.close(); }
      catch (RuntimeException | OutOfMemoryError error) {
        AppDiagnostics.recordFailure("Canvas display cleanup", error);
      }
    }
  }

  private void ensurePresenter132() {
    if (!surface) return;
    if (presenterEpoch132 != surfaceEpoch132) {
      fpsOverlay161.counter.reset();
      closePresenter132();
      presenterEpoch132 = surfaceEpoch132;
      legacySurface132 = false;
    }
    if (presenter132 != null || legacySurface132) return;
    // Keep the display context resident from the first menu for explicit GPU mode.
    // The default CPU mode draws menus directly until its first battlefield.
    if (rendererMode != RendererSettings.GPU && (!activeGame || !page.equals("game"))) return;
    openPresenter205();
  }

  private void openPresenter205() {
    // The menu draws into the display's own hardware Canvas. Disconnect its
    // producer before EGL takes the same buffer queue for the battlefield.
    if (legacyCanvas132 != null) closePresenter132();
    try {
      presenter132 = new GpuPresenter132(getHolder().getSurface(), physicalWidth, physicalHeight);
      // Input can prepare a CPU world before this frame. Repaint it once with
      // the chosen GPU renderer without advancing the simulation.
      if (rendererMode == RendererSettings.GPU) renderedEpoch132 = -1;
    } catch (RuntimeException | OutOfMemoryError error) {
      legacySurface132 = true;
      AppDiagnostics.recordFailure("GPU display initialization", error);
      rendererFailure132(error.toString());
    }
  }

  private boolean pausedPicture203() {
    if (!activeGame || replayGame || !page.equals("game") || lastOutcome != 0) return false;
    if (scrClient200 != null)
      return scrClient200.activeHumanPlayers204() >= 2 && NativeBridge.value(54,0) != 0;
    return nearby != null && nearby.playing && nearby.activeHumanPlayers204() >= 2
        && (nearby.transportPaused203() || NativeBridge.value(54,0) != 0);
  }

  private static final Paint PAUSE_FILTER203 = pauseFilter203();

  private static Paint pauseFilter203() {
    ColorMatrix matrix=new ColorMatrix();
    matrix.setSaturation(0);
    Paint filter=new Paint();
    filter.setColorFilter(new ColorMatrixColorFilter(matrix));
    return filter;
  }

  private void drawLegacyFrame203(Canvas canvas,double dt,boolean grayscale) {
    if(!grayscale){renderCanvas(canvas,dt);return;}
    int layer=canvas.saveLayer(null,PAUSE_FILTER203);
    try{renderCanvas(canvas,dt);}finally{canvas.restoreToCount(layer);}
  }

  private void drawSurface132(double dt) {
    boolean grayscale=pausedPicture203();
    if (activeGame && page.equals("game") && world != null && renderedEpoch132 != surfaceEpoch132)
      renderWorld132(world, 0, clock);
    if (presenter132 != null) {
      boolean firstFrame = launchFramePending199;
      Canvas c = null;
      boolean drawn = false;
      try {
        try {
          try (LaunchTiming205.Span t = firstFrame ? LaunchTiming205.span("Renderer", "Acquire EGL menu canvas") : null) {
            c = presenter132.lockCanvas(physicalWidth, physicalHeight);
          }
          try (LaunchTiming205.Span t = firstFrame ? LaunchTiming205.span("Renderer", "Draw first menu") : null) {
            renderCanvas(c, dt);
          }
          drawn = true;
        } finally {
          if (c != null) try (LaunchTiming205.Span t = firstFrame ? LaunchTiming205.span("Renderer", "Post EGL menu canvas") : null) {
            presenter132.unlockCanvas(c);
          }
        }
        try (LaunchTiming205.Span t = firstFrame ? LaunchTiming205.span("Renderer", "Composite and swap first EGL frame") : null) {
          presenter132.present(gpuWorldVisible132(), logicalWidth, NativeHud.WORLD_BOTTOM, smoothGraphics, grayscale);
        }
        if (firstFrame) LaunchTiming205.note("Renderer", "First menu presented through OpenGL ES and hardware Canvas");
        presentedFrame161();
        return;
      } catch (RuntimeException | OutOfMemoryError error) {
        // A game/UI drawing error retains its original handling. Only display
        // failures disconnect EGL and enter the existing Canvas presenter.
        if (c != null && !drawn) throw error;
        AppDiagnostics.recordFailure("GPU display", error);
        closePresenter132();
        legacySurface132 = true;
        rendererFailure132(error.toString());
        if (activeGame && page.equals("game") && world != null) renderWorld132(world, 0, clock);
        if (drawn) dt = 0; // Do not advance menu/portrait animations twice.
      }
    }
    Canvas c = null;
    boolean drawn161 = false, firstFrame = launchFramePending199;
    try {
      try (LaunchTiming205.Span t = firstFrame ? LaunchTiming205.span("Renderer", "Open and acquire display canvas") : null) {
        if (legacyCanvas132 == null) legacyCanvas132 = new LegacyCanvas132(getHolder().getSurface());
        c = legacyCanvas132.lockCanvas();
      }
      try {
        if (c != null) try (LaunchTiming205.Span t = firstFrame ? LaunchTiming205.span("Renderer", "Draw first menu") : null) {
          drawLegacyFrame203(c, dt, grayscale);
          drawn161 = true;
        }
      } finally {
        if (c != null) try (LaunchTiming205.Span t = firstFrame ? LaunchTiming205.span("Renderer", "Post first display canvas") : null) {
          legacyCanvas132.unlockCanvas(c);
        }
      }
    } catch (RuntimeException | OutOfMemoryError error) {
      if (legacySurface132 || (activeGame && page.equals("game")) || (c != null && !drawn161)) throw error;
      // Some displays can present through EGL but cannot post HWUI directly.
      // The next frame redraws the menu using the original compositor.
      AppDiagnostics.recordFailure("Menu Canvas display", error);
      openPresenter205();
      if (presenter132 == null) throw error;
      return;
    }
    if (firstFrame && drawn161) LaunchTiming205.note("Renderer", "First menu presented through direct Canvas");
    if (drawn161) presentedFrame161();
  }

  private int graphicsMemoryProfile133 = -1;

  private void applyGraphicsMemory133(int profile) {
    if (profile == graphicsMemoryProfile133) return;
    GraphicsMemory133.apply(profile);
    NativeBridge.setGraphicsMemoryProfile(profile);
    graphicsMemoryProfile133 = profile;
    if (profile == GraphicsMemory133.CLASSIC) releaseGraphicsCaches133();
  }

  private void refreshGraphicsMemory133(boolean remastered) {
    applyGraphicsMemory133(GraphicsMemory133.select(activity, remastered));
  }

  // Runs between frames on the renderer worker. GL cleanup must use the
  // presenter's current context, never the Activity's callback thread.
  private void releaseGraphicsCaches133() {
    NativeBridge.trimGraphicsMemory();
    synchronized (surfaceGate) {
      if (surface && presenter132 != null && presenterEpoch132 == surfaceEpoch132) {
        try { presenter132.trimHdResources(); }
        catch (RuntimeException | OutOfMemoryError error) {
          AppDiagnostics.recordFailure("Graphics memory cleanup", error);
          closePresenter132();
          legacySurface132 = true;
          rendererFailure132(error.toString());
        }
      }
      gpuFrame132 = false;
      renderedEpoch132 = -1;
    }
  }

  void trimGraphicsMemory133() {
    enqueue(() -> {
      applyGraphicsMemory133(remasteredGraphics() ? GraphicsMemory133.BASE : GraphicsMemory133.CLASSIC);
      GraphicsMemory133.trim();
      releaseGraphicsCaches133();
    });
  }

  private void applyHd2Selection() { applyHd2Selection(false); }

  private void prepareBattlefield204() {
    matchMs225 = 0; timedFrame225 = 0;
    if (battlefieldSpritesPending204) applyHd2Selection(false);
  }

  private void applyHd2Selection(boolean menuOnly) {
    if (!graphicsChangesAllowed133()) return;
    // Serialize activation with generation replacement; the renderer caches textures on demand.
    synchronized (Hd2SpritePack.class) {
      File root = activity.hd2SpriteRoot();
      Hd2SpritePack.Selection selected = Hd2SpritePack.selection(root);
      File renderDirectory = selected.renderDirectory();
      String prepared = renderDirectory == null ? "" : renderDirectory.getAbsolutePath();
      int structures = selected.carbot ? 0 : prefs.getInt(Hd2SpritePack.STRUCTURE_SKINS, 0);
      if (structures != 0) structures &= Hd2SpritePack.installedStructureSkins(selected.directory);
      ClassicMovies140.configure(selected.directory);
      String path = selected.enabled ? prepared : "";
      ConsoleSkin211 consoleSkin = selected.enabled
          ? ConsoleSkin211.selected(renderDirectory, prefs.getString(ConsoleSkin211.PREFERENCE, "")) : null;
      refreshGraphicsMemory133(!path.isEmpty());
      if (path.equals(activeHd2Directory) && prepared.equals(preparedHd2Directory) && structures == preparedStructureStyles
          && (menuOnly || !battlefieldSpritesPending204)) {
        if (selectedConsoleSkin != consoleSkin) {
          selectedConsoleSkin = consoleSkin;
          RemasteredArt.consoleSkin = consoleSkin;
          if (activeGame) refreshHudGraphics();
        }
        return;
      }
      cinematicCatalogPending206 = true;
      // A style change keeps the HD budget, but its GPU textures belong to the
      // previous pack. Retire them at the same frame boundary as CPU resources.
      releaseGraphicsCaches133();
      // Menu artwork has its own loader. Wait until first gameplay to map and
      // validate battlefield animation files from the selected generation.
      battlefieldSpritesPending204 = menuOnly && !prepared.isEmpty();
      boolean loaded = true;
      if (!menuOnly && !prepared.isEmpty()) {
        loaded = (structures == 0 ? NativeBridge.setHd2Sprites(prepared, selected.enabled)
            : NativeBridge.setHd2StructureSkin(prepared, selected.enabled,
                Hd2SpritePack.structureSkinDirectory(selected.directory).getAbsolutePath(), structures)) > 0;
      }
      if (!loaded) {
        NativeBridge.setHd2Sprites("", false);
        try { Hd2SpritePack.setEnabled(root, false); }
        catch (IOException error) { AppDiagnostics.recordFailure("HD2 sprite selection", error); }
        activeHd2Directory = "";
        preparedHd2Directory = "";
        preparedStructureStyles = 0;
        refreshGraphicsMemory133(false);
        activity.hd2Unavailable();
      } else {
        if (prepared.isEmpty() && (!menuOnly || !preparedHd2Directory.isEmpty()))
          NativeBridge.setHd2Sprites("", false);
        activeHd2Directory = path;
        preparedHd2Directory = prepared;
        preparedStructureStyles = structures;
      }
      selectedConsoleSkin = loaded ? consoleSkin : null;
      RemasteredArt.consoleSkin = selectedConsoleSkin;
      applyInterfaceGraphicsPolicy();
      if (activeGame && world != null) {
        allocateWorldBitmap();
        refreshHudGraphics();
      }
    }
  }

  private void refreshHudGraphics() {
    if (hud == null) return;
    NativeHud previous = hud;
    hud = new NativeHud(art, previous.race, commandMaps, previous.portrait);
    hud.page = previous.page;
    hud.previous = previous.previous;
    commandHover.cancel();
    desktopHudHit = null;
  }

  private boolean remasteredGraphics() {
    return activeHd2Directory != null && !activeHd2Directory.isEmpty();
  }

  // Graphics mode changes only local presentation; multiplayer simulation is unchanged.
  boolean graphicsChangesAllowed133() { return true; }

  void graphicsSettingsChanged133() {
    enqueue(this::applyHd2Selection);
  }

  private void switchGraphics(boolean remastered) {
    if (!graphicsChangesAllowed133() || NativeBridge.value(41, 0) != 0 || preparedHd2Directory.isEmpty()
        || remastered == remasteredGraphics()) return;
    try {
      Hd2SpritePack.setEnabled(activity.hd2SpriteRoot(), remastered);
      applyHd2Selection();
      buttons.clear();
    } catch (IOException error) {
      AppDiagnostics.recordFailure("Graphics switch", error);
      hint = "Could not change graphics. Try again.";
      hintUntil = clock + 3000;
    }
  }

  private void drawGraphicsSwitch(Canvas c) {
    if (!graphicsChangesAllowed133() || !showGraphicsSwitch || preparedHd2Directory.isEmpty() || NativeBridge.value(41, 0) != 0) return;
    float x = 8, y = !replayGame && controls.controlGroups
        ? Math.max(48, 10 + (controlGroupRows() * 32 - 2) * controlGroupScale()) : 48;
    RectF hit = new RectF(x, y, x + 76, y + 32);
    boolean hd = pressed != null && pressed.graphicsSwitch && graphicsSwitchDragging
        ? graphicsSwitchPreview : remasteredGraphics();
    paint.setStyle(Paint.Style.FILL);
    paint.setColor(0xe80b1424); c.drawRoundRect(hit, 16, 16, paint);
    paint.setColor(0xff647da1); paint.setStyle(Paint.Style.STROKE); paint.setStrokeWidth(1);
    c.drawRoundRect(hit, 16, 16, paint); paint.setStyle(Paint.Style.FILL);
    paint.setColor(0xff314b69);
    c.drawRoundRect(new RectF(x + (hd ? 39 : 3), y + 3, x + (hd ? 73 : 37), y + 29), 13, 13, paint);
    hud.small.draw(c, "SD", x + 3, y + 9, 34, 1, hd ? 5 : 7, 0);
    hud.small.draw(c, "HD", x + 39, y + 9, 34, 1, hd ? 7 : 5, 0);
    Button button = new Button(hit, () -> switchGraphics(!remasteredGraphics()), true);
    button.graphicsSwitch = true;
    buttons.add(button);
  }

  private void applyInterfaceGraphicsPolicy() {
    String wanted = NativeBridge.value(41, 0) != 0 ? "" : activeHd2Directory;
    if (wanted == null) wanted = "";
    if (wanted.equals(activeInterfaceDirectory)) return;
    activeInterfaceDirectory = wanted;
    RemasteredArt.configure(wanted.isEmpty() ? null : new File(wanted));
    if (art != null) art = new NativeArt();
    menuLayouts.clear();
    if (glue != null) {
      NativeGlue previous = glue;
      glue = previous.refreshGraphics141(art);
      previous.close();
    }
    for (NativePortrait portrait : briefMovies) if (portrait != null) portrait.refreshGraphics(art);
    if (titleArtwork != null) refreshTitleArtwork141();
    for (StoryPage p : story) refreshStoryArtwork141(p);
    if (remasteredStory != null && RemasteredArt.enabled()) remasteredStory.refreshGraphics141(art);
  }

  private NativeHud createHud(int race) {
    applyInterfaceGraphicsPolicy();
    return new NativeHud(art, race, commandMaps);
  }

  private boolean requireCurrentImports160() {
    if(activity.importsCurrent160())return true;
    activity.requestRequiredImport160();
    return false;
  }

  void resume() {
    foreground = true;
    enqueue(
        () -> {
          if(!requireCurrentImports160()){foreground=false;return;}
          // The initial Activity resume is queued before the first menu frame.
          // Only a running match needs battlefield sprites during a resume.
          applyHd2Selection(!activeGame);
          lastTime = 0;
          fpsOverlay161.counter.reset();
          if (audio != null) audio.foreground(true);
          syncAudio();
        });
  }

  // A remounted card invalidates old mmap-backed archive handles. Reopen data
  // on the engine worker without ending or rebuilding the live simulation.
  void reopenStorage(Runnable ready,java.util.function.Consumer<String> failed) {
    enqueue(()->{
      try {
        if(!GameDataStorage.available(activity,gameFiles))throw new IOException("Game data storage is unavailable.");
        loadArchives();
        if(activeMapSource!=null) {
          NativeBridge.open(3,activeMapSource.getPath());
          if (missionCode > 0) NativeBridge.setCampaignAudioBinding193(campaignAudioBinding193);
        }
        lastTime=0;accumulator=0;
        activity.runOnUiThread(ready);
      }catch(Exception e){
        AppDiagnostics.recordFailure("Reopen game data after storage removal",e);
        activity.runOnUiThread(()->failed.accept(e.getMessage()));
      }
    });
  }

  void suspend() {
    foreground = false;
    enqueue(
        () -> {
          accumulator = 0;
          fpsOverlay161.counter.reset();
          interruptInputNow136();
          if (audio != null) audio.foreground(false);
          syncAudio();
        });
  }

  void returnToMain199() {
    enqueue(
        () -> {
          if(!requireCurrentImports160())return;
          try {
            NativeBridge.endGame();
            loadArchives();
            applyHd2Selection(true);
            art = new NativeArt();
            menuLayouts.clear();
            showMain();
          } catch (Exception e) {
            error(e);
          }
        });
  }

  void shutdown() {
    if(nearbyRadio!=null)nearbyRadio.close();
    running = false;
    activity.runOnUiThread(this::hideTextKeyboard192);
    Choreographer.getInstance().removeFrameCallback(this);
    synchronized (gate) {
      gate.notifyAll();
    }
  }

  void checkDataMove(java.util.function.Consumer<Boolean> callback) {
    if(worker==null||!worker.isAlive()){callback.accept(true);return;}
    enqueue(()->{boolean allowed=!activeGame && nearby==null && nearbyRadio==null && pendingScreen==null && !page.equals("loading") && !page.equals("briefing") && !page.equals("story") && !page.equals("movie");
      activity.runOnUiThread(()->callback.accept(allowed));});
  }

  void awaitShutdown() throws java.io.IOException {
    try {if(worker!=null)worker.join();}
    catch(InterruptedException e){Thread.currentThread().interrupt();throw new java.io.IOException("Game shutdown interrupted.",e);}
  }

  private JSONObject coreDataSnapshot139;
  private boolean coreDataScanned139;
  private volatile String coreDataReport139 = "Core game-file fingerprints: open diagnostics from the menu or connect to a game.\n";
  private volatile String multiplayerProblem139 = "";

  // Only the engine worker reads files. Reuse fingerprints until the imported
  // archives are reopened; never hash hundreds of MB on each lobby edit/frame.
  private JSONObject multiplayerCoreData139() {
    if (!coreDataScanned139) {
      coreDataScanned139 = true;
      try {
        coreDataSnapshot139 = CoreDataDiagnostics139.scan(new File(gameFiles, "mpq"));
        coreDataReport139 = CoreDataDiagnostics139.format(coreDataSnapshot139);
      } catch (IOException | RuntimeException error) {
        coreDataSnapshot139 = null;
        coreDataReport139 = "Core game-file fingerprints unavailable: " + error.getMessage() + "\n";
      }
    }
    return CoreDataDiagnostics139.read(coreDataSnapshot139);
  }

  private void invalidateCoreData139() {
    coreDataSnapshot139 = null;
    coreDataScanned139 = false;
    coreDataReport139 = "Core game-file fingerprints: open diagnostics from the menu or connect to a game.\n";
    multiplayerProblem139 = "";
  }

  private volatile String graphicsDiagnostics136 = "Graphics cache snapshot not available yet";
  // Retained when returning to App Options; written/read only by the worker.
  private String lastConnectionPanel155 = "";
  private volatile long graphicsDiagnosticsAt136;
  private final java.util.concurrent.atomic.AtomicBoolean diagnosticsQueued136 =
      new java.util.concurrent.atomic.AtomicBoolean();

  // The Activity only requests/reads published strings. Engine and GPU accounting
  // stay on the renderer worker, including while App Options has no Surface.
  private String eudRecoveryDetails() {
    if (!activeGame || (NativeBridge.value(61, 0) & 1) == 0) return "";
    String counts = "\nEUD recovery: enabled; skipped operations: " + NativeBridge.value(60, 0);
    int frame = NativeBridge.value(64, 0);
    if (frame < 0) return counts;
    String[] operations = {"", "condition opcode", "action opcode", "condition player",
        "action player", "condition read", "action read", "action write"};
    int kind = NativeBridge.value(66, 0);
    String operation = kind > 0 && kind < operations.length ? operations[kind] : "operation";
    return counts + String.format(Locale.ROOT, "\nFirst skipped %s at 0x%08X, frame %d",
        operation, NativeBridge.value(65, 0), frame);
  }

  void requestDiagnosticsRefresh136() {
    if (diagnosticsQueued136.compareAndSet(false, true)) enqueue(() -> {
      diagnosticsQueued136.set(false);
      refreshGraphicsDiagnostics136();
      if (!activeGame) multiplayerCoreData139();
    });
  }

  void setDiagnostics159(boolean enabled) {
    Diagnostics159.setEnabled(enabled);
    enqueue(()->{
      NativeBridge.command(50,enabled?1:0,0,0,0);
      Diagnostics159.nativeReport(NativeBridge.text(20));
      refreshGraphicsDiagnostics136();
    });
  }

  private void refreshGraphicsDiagnostics136() {
    try {
      if(Diagnostics159.enabled())Diagnostics159.nativeReport(NativeBridge.text(20));
      AppDiagnostics.details159(Diagnostics159.report());
      graphicsDiagnostics136 = GraphicsDiagnostics136.format(remasteredGraphics(),
          rendererMode == RendererSettings.GPU, GraphicsMemory133.currentProfile(),
          NativeBridge.graphicsMemoryStats136(), RemasteredArt.memoryStats136(),
          Hd2Movie.memoryStats136(), GraphicsMemory133.policyDiagnostics())
          + "\n" + lastConnectionPanel155;
      graphicsDiagnosticsAt136 = System.nanoTime();
    } catch (RuntimeException | OutOfMemoryError unavailable) {
      graphicsDiagnostics136 = "Graphics cache snapshot unavailable: " + unavailable.getClass().getSimpleName()
          + "\n" + lastConnectionPanel155;
      graphicsDiagnosticsAt136 = System.nanoTime();
    }
  }

  String diagnostics() {
    long at = graphicsDiagnosticsAt136;
    return diagnostics+"\n"+lastNetworkDiagnostics+"\n\n"+coreDataReport139
        + (multiplayerProblem139.isEmpty() ? "" : "Multiplayer issue: " + multiplayerProblem139 + "\n")
        + "\n"+graphicsDiagnostics136
        + (at == 0 ? "" : "Snapshot age: " + Math.max(0, (System.nanoTime()-at)/1000000000L) + " s\n");
  }

  // Right edge of the rounded corner/camera exclusion, measured into the
  // game surface. Read window geometry only on the Android UI thread.
  private volatile int resourceInsetPx;

  @Override
  public WindowInsets onApplyWindowInsets(WindowInsets insets) {
    WindowInsets result = super.onApplyWindowInsets(insets);
    updateResourceInset(getRootWindowInsets());
    return result;
  }

  @Override
  protected void onLayout(boolean changed, int l, int t, int r, int b) {
    super.onLayout(changed, l, t, r, b);
    updateResourceInset(getRootWindowInsets());
  }

  private void updateResourceInset(WindowInsets insets) {
    if (insets == null || getWidth() == 0) return;
    View root = getRootView();
    int[] origin = new int[2];
    getLocationInWindow(origin);
    int right = root.getWidth();
    if (Build.VERSION.SDK_INT >= 31) {
      RoundedCorner corner = insets.getRoundedCorner(RoundedCorner.POSITION_TOP_RIGHT);
      if (corner != null && origin[1] < corner.getCenter().y)
        right = Math.min(right, corner.getCenter().x);
    } else {
      // Older Android versions do not expose the physical corner radius.
      right -= Math.round(12 * getResources().getDisplayMetrics().density);
    }
    if (Build.VERSION.SDK_INT >= 28 && insets.getDisplayCutout() != null)
      right = Math.min(right, root.getWidth() - insets.getDisplayCutout().getSafeInsetRight());
    resourceInsetPx = Math.max(0, origin[0] + getWidth() - right);
  }

  @Override
  public void surfaceCreated(SurfaceHolder h) {
    synchronized (surfaceGate) {
      surfaceEpoch132++;
      surface = true;
    }
    synchronized (gate) {
      gate.notifyAll();
    }
  }

  @Override
  public void surfaceChanged(SurfaceHolder h, int format, int w, int height) {
    if (w <= 0 || height <= 0) return;
    final int epoch;
    synchronized (surfaceGate) { epoch = surfaceEpoch132; }
    enqueue(() -> {
      synchronized (surfaceGate) {
        if (!surface || surfaceEpoch132 != epoch) return;
        if (physicalWidth == w && physicalHeight == height) return;
        physicalWidth = w;
        physicalHeight = height;
        // HWUI keeps a producer for its SurfaceTexture, and EGL may still
        // hold a buffer at the pre-rotation size. Retire both before drawing
        // the newly measured viewport or dispatching input against it.
        closePresenter132();
        presenterEpoch132 = -1;
        renderedEpoch132 = -1;
      }
      interruptInputNow136();
      if (activeGame) resizeWorld();
    });
  }

  @Override
  public void surfaceDestroyed(SurfaceHolder h) {
    interruptInput136();
    final int destroyedEpoch;
    // Wait only for outstanding GPU/Canvas work, never a slow mission load.
    // No rendering or buffer swap can use this Surface after the gate closes.
    synchronized (surfaceGate) {
      surface = false;
      destroyedEpoch = surfaceEpoch132;
    }
    enqueue(() -> {
      syncAudio();
      synchronized (surfaceGate) {
        if (presenterEpoch132 == destroyedEpoch) closePresenter132();
      }
    });
  }

  @Override
  public void doFrame(long nanos) {
    if (!running) return;
    requested = nanos;
    synchronized (gate) {
      gate.notifyAll();
    }
    Choreographer.getInstance().postFrameCallback(this);
  }

  private final ReplayPresent198 replayPresent198=new ReplayPresent198();
  private boolean presentPass198=true;
  private void loop() {
    boolean interaction198=false;
    long processed = 0;
    try {
      long waitForFirstFrame = 0;
      try (LaunchTiming205.Binding startup = launchFramePending199 ? activity.launchTiming205.bind() : null) {
        LaunchTiming205.end("Renderer", "Dispatch worker and acquire engine lock", rendererDispatch206);
        try (LaunchTiming205.Span t = LaunchTiming205.span("Renderer", "Apply display settings and clear prior interface state")) {
          loadGraphicsSettings();
          RemasteredArt.configure(null);
          LaunchTiming205.note("Renderer", rendererMode == RendererSettings.GPU ? "GPU renderer selected" : "CPU renderer selected");
        }
        try (LaunchTiming205.Span t = LaunchTiming205.span("Archives", "Prepare all renderer archives")) {
          loadArchives();
        }
        if (launchFramePending199) activity.launchTiming205.mark("Game archives open");
        try (LaunchTiming205.Span t = LaunchTiming205.span("Graphics", "Select graphics pack and apply memory and interface settings")) {
          applyHd2Selection(true);
        }
        if (LaunchTiming205.current() != null) {
          if (preparedHd2Directory.isEmpty()) LaunchTiming205.note("Graphics", "Classic selected; no HD generation available");
          else {
            LaunchTiming205.note("Graphics", remasteredGraphics() ? "HD menu graphics selected" : "Classic selected with an imported HD generation");
            LaunchTiming205.note("Graphics", "Battlefield sprite mapping deferred to first match");
          }
        }
        try (LaunchTiming205.Span t = LaunchTiming205.span("Menu", "Initialize art loader")) {
          art = new NativeArt();
        }
        try (LaunchTiming205.Span t = LaunchTiming205.span("Menu", "Read and parse bundled mission list")) {
          missions = new JSONArray(new String(NativeData.read(activity.getAssets().open("native/missions.json"), 262144), "UTF-8"));
        }
        try (LaunchTiming205.Span t = LaunchTiming205.span("Menu", "Read and parse bundled command map")) {
          commandMaps = new JSONObject(new String(NativeData.read(activity.getAssets().open("native/commands.json"), 262144), "UTF-8"));
        }
        try (LaunchTiming205.Span t = LaunchTiming205.span("Audio", "Transfer title audio or initialize output")) {
          startTitleAudio201();
        }
        NativeBridge.command(50,Diagnostics159.enabled()?1:0,0,0,0);
        try (LaunchTiming205.Span t = LaunchTiming205.span("Menu", "Enter main menu and select music")) {
          showMain();
        }
        if (launchFramePending199) activity.launchTiming205.mark("Menu assets ready");
        if(launchFramePending199 && glue==null)throw new IOException(failure);
        waitForFirstFrame = LaunchTiming205.begin("Renderer", "Wait for drawable surface, resume tasks and frame callback");
      }
      while (running) {
        Runnable task;
        while ((task = tasks.poll()) != null) {
          interaction198=true;
          try {
            task.run();
          } catch (Exception e) {
            error(e);
          }
        }
        if(nearby!=null&&nearby.playing&&nearby.finished()&&(!foreground||!surface))nearby.tick(16);
        boolean orderedPause104=activeGame&&nearby!=null&&nearby.playing&&!replayGame&&page.equals("game")&&NativeBridge.value(41,0)!=0;
        int pauseCommand104=eudPause104.update(orderedPause104,gameModalPauses151()&&lastOutcome==0);
        if(pauseCommand104!=0)NativeBridge.command(43,pauseCommand104==16?1:0,0,0,0);
        if(nearbyRadio!=null&&nearby!=null&&nearby.host)nearbyRadio.lobby198(nearby.mapName,nearby.joined(),nearby.humans(),nearby.acceptingJoins204());
        if(nearby!=null)nearby.pulse(!foreground || (!orderedPause104 && page.equals("game") && gameModalPauses151() && lastOutcome==0));
        long frame = requested;
        if (!surface
            || !foreground
            || (launchCover199 && !launchFramePending199)
            || frame == processed
            || (page.equals("game") && modal.isEmpty() && frame - processed < 1000000000L / fps - 500000)) {
          synchronized (gate) {
            gate.wait(16);
          }
          continue;
        }
        processed = frame;
        double now = frame / 1000000.,
            dt = launchCover199 || lastTime == 0 ? 0 : Math.max(0, Math.min(100, now - lastTime));
        lastTime = now;
        clock += dt;
        long begin = System.nanoTime(),drawNs159=0;
        try (LaunchTiming205.Binding firstFrame = launchFramePending199 ? activity.launchTiming205.bind() : null) {
          synchronized (surfaceGate) {
            if (!surface) continue;
            if (firstFrame != null) {
              LaunchTiming205.end("Renderer", "Wait for drawable surface, resume tasks and frame callback", waitForFirstFrame);
              waitForFirstFrame = 0;
            }
            try (LaunchTiming205.Span t = firstFrame != null ? LaunchTiming205.span("Renderer", "Set up first menu presenter") : null) {
              ensurePresenter132();
            }
          }
          boolean fast198=activeGame && replayGame && page.equals("game") && modal.isEmpty() && !replaySeeking
              && NativeBridge.value(28,0)==0 && NativeBridge.value(46,0)==0 && NativeBridge.value(8,0)<NativeBridge.value(26,0)
              && NativeBridge.value(47,0)>0 && NativeBridge.value(48,0)>=4;
          presentPass198=replayPresent198.due(fast198,interaction198,now);
          interaction198=false;
          if(!launchCover199)tick(dt);
          if(!presentPass198 && activeGame && replayGame && page.equals("game") && modal.isEmpty())continue;
          long drawBegin=System.nanoTime();
          synchronized (surfaceGate) {
            if (!surface) continue;
            ensurePresenter132();
            drawSurface132(dt);
          }
          drawNs159=System.nanoTime()-drawBegin;
          drawWindowMs+=drawNs159/1e6;
          prepareNearbyAfterFrame135();
        } catch (Exception e) {
          if (launchFramePending199) throw e;
          error(e);
        }
        long totalNs159=System.nanoTime()-begin;
        if(Diagnostics159.enabled())Diagnostics159.frame(activeGame?NativeBridge.value(8,0):0,totalNs159,drawNs159,activeGame&&page.equals("game"));
        double ms = totalNs159 / 1e6;
        renderedFrames++;
        totalRenderMs += ms;
        maxRenderMs = Math.max(maxRenderMs, ms);
        frameWindowMs+=ms;
        long diagnosticsNow=System.nanoTime()/1000000;
        if (diagnosticsAt==0)diagnosticsAt=diagnosticsNow;
        if (diagnosticsNow-diagnosticsAt>=1000) {
          long count=renderedFrames-diagnosticsFrames;
          if(!activeGame || (page.equals("game") && modal.isEmpty())) {
            displayFps=count*1000.0/(diagnosticsNow-diagnosticsAt);
            drawMs=count>0?drawWindowMs/count:0;frameMs=count>0?frameWindowMs/count:0;
          }
          diagnosticsAt=diagnosticsNow;diagnosticsFrames=renderedFrames;drawWindowMs=frameWindowMs=0;
          if(nearby!=null)lastNetworkDiagnostics=nearby.diagnostics()+"\n"+(nearbyRadio==null?"":nearbyRadio.diagnostics());
          diagnostics =
              "Runtime: native C++ / JNI ("
                  + Build.SUPPORTED_ABIS[0]
                  + ")\n"
                  + "Display: " + (presenter132 == null ? "hardware Canvas" : "OpenGL ES + hardware Canvas") + "\n"
                  + "World renderer: " + (rendererMode == RendererSettings.GPU ? "GPU" : "CPU") + "\n"
                  + "Audio: native PCM mixer / AudioTrack\n"
                  + "WebView: not used\n"
                  + "Frames drawn: "
                  + renderedFrames
                  + "\nRecent display rate: "+String.format(Locale.ROOT,"%.1f FPS; draw %.2f ms/frame; total frame work %.2f ms/frame",displayFps,drawMs,frameMs)
                  + "\nAverage frame work: "
                  + String.format(Locale.ROOT, "%.2f", totalRenderMs / renderedFrames)
                  + " ms\nWorst frame work: "
                  + String.format(Locale.ROOT, "%.2f", maxRenderMs)
                  + " ms\nSimulation frame: "
                  + (activeGame ? NativeBridge.value(8, 0) : 0)
                  + "\nMission: "
                  + missionCode
                  + "\nNearby: " + (nearby==null ? "Inactive" : (nearby.host ? "Host" : "Guest")+" / "+nearby.status)
                  + eudRecoveryDetails()
                  + "\nLast error: "
                  + failure;
          refreshGraphicsDiagnostics136();
          AppDiagnostics.session("Page: " + page + "; active match=" + activeGame + "\n" + diagnostics
              + "\n" + graphicsDiagnostics136);
        }
      }
    } catch (Throwable e) {
      AppDiagnostics.recordFailure("Renderer stopped", e);
      failure = e.toString();
      activity.runOnUiThread(() -> activity.nativeFailure(this,failure));
    } finally {
      cancelScrLookup200();
      if(scrClient200!=null){scrClient200.close();scrClient200=null;}
      closePresenter132();
      closeCinematic144();
      if (audio != null) audio.close();
      if (hud != null) hud.close();
      closeGlue();
      closeBriefMovies();
      ClassicMovies140.configure(null);
      GameLocales149.clear();
      NativeBridge.setHd2Sprites("", false);
      NativeBridge.close();
    }
  }

  private void loadArchives() throws Exception {
    try (LaunchTiming205.Span t = LaunchTiming205.span("Archives", "Verify import requirements and clear old state")) {
      if(!requireCurrentImports160())throw new IOException("Game data must be reimported before playing.");
      invalidateCoreData139();
      campaignTitles192.clear();missionTitles192.clear();
      musicThemeStarts.clear();
      separateMusicThemes140.clear();
      radioUnreadable262 = false;
      radioFreeZerg223 = false;
    }
    String savedText=prefs.getString("ui-language","en");
    String textPreference149=prefs.getBoolean("ui-language-auto",savedText.equals("en"))?"auto":savedText;
    String mediaPreference149=prefs.getString(GameLocales149.MEDIA_PREFERENCE,"auto");
    GameLocales149.Selection languages149;
    try (LaunchTiming205.Span t = LaunchTiming205.span("Archives", "Check language handoff and configure engine locales")) {
      File generation149=Hd2SpritePack.current(activity.hd2SpriteRoot());
      if (!activity.consumeLaunchLanguages204(gameFiles,generation149)) {
        LaunchTiming205.note("Archives", "Renderer refreshed language availability");
        if (launchFramePending199) GameLocales149.inspectForMenu210(gameFiles,generation149,activity.getCacheDir());
        else GameLocales149.inspectFresh150(gameFiles,generation149);
      } else LaunchTiming205.note("Archives", "Renderer reused verified language availability");
      languages149=GameLocales149.configure(gameFiles,generation149,textPreference149,mediaPreference149);
      NativeBridge.setContentLanguages149(generation149==null?"":generation149.getAbsolutePath(),
          languages149.textLocales(textPreference149),languages149.mediaLocales(mediaPreference149),
          languages149.preferredCoreUnitFiles(mediaPreference149));
    }
    String[] core = {"STARDAT.MPQ", "BROODAT.MPQ", "patch_rt.mpq"};
    for (int i = 0; i < core.length; i++) {
      try (LaunchTiming205.Span t = LaunchTiming205.span("Archives", "Open " + core[i])) {
        NativeBridge.open(i, new File(new File(gameFiles, "mpq"), core[i]).getPath());
      }
    }
    try (LaunchTiming205.Span t = LaunchTiming205.span("Archives", "Read and select stat_txt.tbl")) {
      GameLanguage.selectDataTable149(NativeBridge.asset(-1, "rez/stat_txt.tbl"));
    }
    try (LaunchTiming205.Span t = LaunchTiming205.span("Archives", "Apply menu language preference")) {
      PortText.select(languages149.resolveText(textPreference149));
      prefs.edit().putBoolean("russian-data", GameLanguage.russianData).apply();
    }
    String[] bundle = {
      InterfaceData.NAME, MusicData.NAME, "StarDroid-Music-BroodWar.zip",
      StoryData.NAME, "StarDroid-Story-BroodWar.zip", StoryData.MOVIES, StoryData.EXP_MOVIES
    };
    String[] names = {"Interface", "StarCraft music", "Brood War music", "StarCraft story", "Brood War story",
        "StarCraft movies", "Brood War movies"};
    availableMovies.clear();
    availableSmkMovies144.clear();
    cinematicCatalogPending206 = true;
    for (int i = 0; i < bundle.length; i++) {
      String label = names[i];
      try (LaunchTiming205.Span total = LaunchTiming205.span("Optional archives", label)) {
        File source;
        try (LaunchTiming205.Span t = LaunchTiming205.span("Optional archives", "Locate " + label)) {
          source = i==3||i==4 ? GameLocales149.campaignSource(gameFiles,bundle[i]) : ProjectFiles.existing(gameFiles, bundle[i]);
        }
        if (i < 5) {
          File p;
          try (BundleTrace206 trace = LaunchTiming205.current() != null ? new BundleTrace206(label) : null) {
            p = NativeData.prepare(source, archiveCache210, "content" + i, trace);
          }
          try (LaunchTiming205.Span t = LaunchTiming205.span("Optional archives", "Attach or clear " + label)) {
            NativeBridge.open(4 + i, p == null ? "" : p.getPath());
          }
        } else {
          // Cinematics are opened individually on demand. Close the old mapping
          // before reclaiming full-movie caches created by earlier versions.
          NativeBridge.open(4 + i, "");
          NativeData.discard(archiveCache210, "content" + i);
          if (!source.isFile()) {
            LaunchTiming205.note("Optional archives", label + " bundle absent");
            continue;
          }
          try (LaunchTiming205.Span t = LaunchTiming205.span("Cinematics", "Read " + label + " manifest");
              java.util.zip.ZipFile z = new java.util.zip.ZipFile(source)) {
            JSONArray entries = new JSONObject(new String(NativeData.read(z.getInputStream(z.getEntry("manifest.json")), 131072), "UTF-8")).getJSONArray("entries");
            for (int j = 0; j < entries.length(); j++) availableSmkMovies144.add(NativeArt.normal(entries.getJSONObject(j).getString("name")));
            LaunchTiming205.count("Cinematics", "Imported SMK entries", entries.length());
          }
        }
      }
    }
    availableMovies.addAll(availableSmkMovies144);
    LaunchTiming205.note("Cinematics", "Original and localized WebM catalog checks deferred until a movie is listed or played");
  }

  /** Timings from the MPQ cache builder use the current renderer startup only. */
  private static final class BundleTrace206 implements NativeData.CacheTrace, AutoCloseable {
    private final String label;
    private String stage;
    private long start;
    BundleTrace206(String label) { this.label = label; }
    public void stage(String next) {
      close();
      stage = next;
      start = LaunchTiming205.begin("Optional archives", stage);
    }
    public void outcome(String detail) { LaunchTiming205.note("Optional archives", label + ": " + detail); }
    public void payload(int blocks, long bytes) {
      LaunchTiming205.count("Optional archives", "Compressed blocks copied", blocks);
      LaunchTiming205.count("Optional archives", "Compressed payload bytes copied", bytes);
    }
    @Override public void close() {
      if (stage != null) LaunchTiming205.end("Optional archives", stage, start);
      stage = null;
    }
  }

  private boolean cinematicAvailable206(String path) {
    // SMK presence already proves availability. Playback still prefers a localized WebM.
    if (availableSmkMovies144.contains(path)) return true;
    if (cinematicCatalogPending206) {
      refreshCascCinematics144();
      cinematicCatalogPending206 = false;
    }
    return availableMovies.contains(path);
  }

  private void refreshCascCinematics144() {
    for (String catalogPath : CinematicCatalog.names()) {
      String path = NativeArt.normal(catalogPath);
      if (ClassicMovies140.file(path) != null || availableSmkMovies144.contains(path)) availableMovies.add(path);
      else availableMovies.remove(path);
    }
  }

  private void closeCinematic144() {
    NativeArt.Movie old = cinematic;
    cinematic = null; cinematicDone = null;
    cinematicSubtitles150 = CinematicSubtitles150.EMPTY;
    if (old != null) old.close();
  }

  private void error(Exception e) {
    closeCinematic144();
    AppDiagnostics.recordFailure("Engine error (returned to menu)", e);
    closeNearby();
    failure = e.toString();
    android.util.Log.e("StarDroid", "Native host", e);
    activeGame = false;
    page = "main";
    logicalWidth = 640;
    closeGlue();
    if (hud != null) {
      hud.close();
      hud = null;
    }
    modal = "error";
    // Keep the full exception in diagnostics. Show the cause first in the game dialog.
    hint = e.getMessage() == null || e.getMessage().isEmpty() ? failure : e.getMessage();
  }

  private void playIntroduction() {
    modal = "intro-choose";
  }

  private boolean playCinematic(String path, boolean broodwar, Runnable next, boolean explainMissing) {
    if (!cinematicAvailable206(path)) {
      if (explainMissing) message("Import a complete StarCraft installation or "
          + (broodwar ? "BroodWar.mpq" : "StarCraft.mpq") + " in App Options to play this cinematic.");
      return false;
    }
    try {
      closeCinematic144();
      closeGlue(); closeBriefMovies();
      if (hud != null) {hud.close(); hud = null;}
      NativeBridge.endGame(); activeGame = false;
      NativeBridge.sound(null, 63, false);
      NativeBridge.sound(null, 62, false);
      Exception originalFailure = null;
      String webm149=path.replace('\\','/').toLowerCase(Locale.ROOT).replaceFirst("\\.smk$", ".webm");
      for(File localizedMovie149:GameLocales149.mediaFiles(webm149)) {
        try {cinematic=NativeArt.Movie.cascCinematic144(localizedMovie149,path);break;}
        catch(Exception unavailable){originalFailure=unavailable;}
      }
      if (cinematic==null&&availableSmkMovies144.contains(path)) {
        int movieSlot = broodwar ? 10 : 9;
        try {
          File source = ProjectFiles.existing(gameFiles, broodwar ? StoryData.EXP_MOVIES : StoryData.MOVIES);
          File movie = NativeData.prepareEntry(source, archiveCache210, "cinematic", path);
          if (movie == null) throw new IOException("Imported cinematic is unavailable");
          NativeBridge.open(movieSlot, movie.getPath());
          cinematic = new NativeArt.Movie(movieSlot, path);
        } catch (Exception unavailable) { originalFailure = unavailable; }
        finally {
          // libsmacker copies its movie; temporary storage is no longer needed.
          NativeBridge.open(movieSlot, "");
          NativeData.discard(archiveCache210, "cinematic");
        }
      }
      if (cinematic == null) {
        File file = ClassicMovies140.file(path);
        if (file == null) throw new IOException("Imported cinematic is unavailable", originalFailure);
        cinematic = NativeArt.Movie.cascCinematic144(file, path);
      }
      cinematicSubtitles150 = CinematicSubtitles150.load(path);
      cinematicDone = next;
      cinematicStart = clock;
      page = "movie"; logicalWidth = 640; modal = "";
      return true;
    } catch (Exception e) {error(e); return true;}
  }

  private void finishCinematic() {
    if (cinematic == null) return;
    Runnable next = cinematicDone;
    closeCinematic144();
    if (next != null) next.run(); else showMain();
  }

  private void chooseMission(JSONObject m) {
    if(!missionAvailable152(m)) {message("Complete the previous mission to unlock this mission.");return;}
    if (m.has("cinematic")) {
      final int race = listRace;
      playCinematic(m.optString("cinematic"), m.optString("game").equals("broodwar"),
          () -> {showCampaign(); missionList(race);}, true);
    } else {
      String variant=campaignProgress.missionVariant(selectedProfile,m.optString("id"));
      JSONObject resolved=missionById152(variant);
      loadMission(resolved==null?m:resolved);
    }
  }

  private void closeGlue() {
    if(replayThumbnail!=null){replayThumbnail.recycle();replayThumbnail=null;}
    replayPreviewUnavailable=false;
    hoverButton = -1;
    commandHover.cancel();
    if (glue != null) {
      glue.close();
      glue = null;
    }
  }

  private void closeBriefMovies() {
    closeStory127();
    for (int i = 0; i < 4; i++) {
      if (briefMovies.get(i) != null) briefMovies.get(i).close();
      briefMovies.set(i, null);
    }
  }

  private void screen(String name, String bin, String pal, boolean slide) {
    closeGlue();
    applyInterfaceGraphicsPolicy();
    menuHoverX=menuHoverY=-1;hoverButton=-1;
    page = name;
    logicalWidth = 640;
    modal = "";
    try {
      glue = new NativeGlue(art, bin, pal, slide, launchFramePending199);
    } catch (Exception e) {
      failure = "Interface: " + e.getMessage();
      AppDiagnostics.recordFailure("Menu loading failed: " + bin, e);
      glue = null;
    }
    lastTime = 0;
    slideLocked = !slide;
  }

  private void refreshTitleArtwork141() {
    try {
      try {
        NativeArt.PCX title = new NativeArt.PCX(NativeBridge.asset(expansion ? 1 : 0,
            "glue/title/title.pcx"), false, -1);
        RemasteredArt.pcx("glue/title/title.pcx", title);
        titleArtwork = title.image;
      } catch (RuntimeException unavailable) {
        titleArtwork = art.pcx("glue/title/title.pcx", false, -1).image;
      }
    } catch (RuntimeException unavailable) {
      // The optional splash must never prevent opening the game menu.
      titleArtwork = null;
    }
  }

  private void showMain() {
    statisticsSession195=null;
    if(replayGame)expansion=replayReturnExpansion;replayGame=false;
    multiplayerSaves=false;multiplayerGame=false;
    closeNearby();
    results = null;
    closeCinematic144();
    NativeBridge.endGame();
    activeGame = false;
    campaign = null;
    currentMission = null;
    lastOutcome = 0;
    if (hud != null) {
      hud.close();
      hud = null;
    }
    closeBriefMovies();
    screen("main", "glumain", "palmm", false);
    music("title");
  }

  private void showReplays() {
    statisticsSession195=null;
    replayBrowserGeneration++;
    if(replayGame)expansion=replayReturnExpansion;
    replayGame=false;activeGame=false;campaign=null;currentMission=null;lastOutcome=0;
    closeNearby();NativeBridge.endGame();closeBriefMovies();
    if(hud!=null){hud.close();hud=null;}
    results=null;multiplayerGame=false;multiplayerSaves=false;
    screen("replays","gluload","palnl",true);
    if(glue==null)screen("replays","glucustm","palnl",true);
    music("title");refreshReplays();
  }

  private void refreshReplays() {
    try {
      replayFiles=replays.list();
      if(selectedReplay==null||!replayFiles.contains(selectedReplay))selectedReplay=replayFiles.isEmpty()?null:replayFiles.get(0);
      replayOffset=Math.min(replayOffset,replayMaxOffset());selectReplay(selectedReplay);
    } catch(Exception e){replayFiles=Collections.emptyList();selectReplay(null);replayMessage(e.getMessage());}
  }

  private RectF replayListBounds() {
    NativeArt.Widget box=glue==null?null:glue.name.equals("gluload")?ReplayMenuLayout160.list(glue.layout):glue.layout.get(5);
    return box==null?new RectF(60,130,348,248):box.rect();
  }
  private float replayMaxOffset(){return Math.max(0,replayFiles.size()*22-replayListBounds().height());}
  private void selectReplay(File file) {
    if(replayThumbnail!=null)replayThumbnail.recycle();replayThumbnail=null;replayPreviewUnavailable=false;
    selectedReplay=file;replayDetails="";replayValid=false;replayPlayers.clear();replayRaces.clear();replayNames.clear();replayMapSettings=false;replayRecordedPlayer=0;replayNotice="";
    if(file==null)return;
    try {
      byte[] data=replays.read(file);
      String[] rows=GameLanguage.decode(NativeBridge.replayInfo(data)).split("\n");
      String[] info=rows[0].split("\t",-1);replayExpansion=info[1].equals("1");
      replayMapSettings=info.length>5&&info[5].equals("1");
      int recordedSpeed=info.length>7?Integer.parseInt(info[7]):6;
      recordedFrameMs225=ReplayPacing100.baseInterval(recordedSpeed>=0&&recordedSpeed<=6?recordedSpeed:6);
      replayDetails=info[3]+"\n"+(replayExpansion?"Brood War":"StarCraft")+"\n"+replayTime(Integer.parseInt(info[0]));
      for(int i=1;i<rows.length;i++){String[] player=rows[i].split("\t",-1);int slot=Integer.parseInt(player[0]),race=Integer.parseInt(player[1]);replayPlayers.add(slot);replayRaces.add(race);replayNames.put(slot,player[2]);replayDetails+="\n"+player[2]+" · "+(race<3?MatchSetup.RACES[race]:PortText.text("Neutral"));}
      replayRecordedPlayer=info.length>6?Integer.parseInt(info[6]):replayPlayers.isEmpty()?0:replayPlayers.get(0);
      if(replayRecordedPlayer<0||replayRecordedPlayer>=8)throw new IOException("Invalid replay player");
      replayValid=true;
      try {replayThumbnail=mapPreviews.create(NativeBridge.replayScenario(data));}
      catch(Exception unavailable){replayPreviewUnavailable=true;}
    }catch(Exception e){replayMessage(e.getMessage());}
  }

  private static String replayTime(int frames){int seconds=PlayerStatistics195.displaySeconds243(frames);return String.format(Locale.ROOT,"%d:%02d",seconds/60,seconds%60);}

  private void drawReplayBrowser(Canvas c) {
    if(glue==null){drawMenuUnavailable(c,this::showCampaign);return;}
    // gluload omits pinfo in some data sets. Its replacement must slide with
    // the imported panels even while labels and input remain transition-gated.
    if(glue.name.equals("gluload")&&!ReplayMenuLayout160.hasDetailsPanel(glue)) {
      float shift=ReplayMenuLayout160.detailsShift164(glue);
      try {
        int glass=art.pcx("glue/"+glue.paletteName+"/teffect.pcx",false,-1).pixels[1]&255;
        Bitmap panel=art.pcx("glue/load/pinfo.pcx",true,glass).image;
        RectF bounds=ReplayMenuLayout160.detailsPanel();bounds.offset(shift,0);
        ReplayMenuLayout160.drawDetailsPanel163(c,panel,bounds,false);
      } catch(Exception missing) {
        c.save();c.translate(shift,0);replayPanel(c,390,104,218,250);c.restore();
      }
    }
    if(glue.exiting||!glue.transitionDone())return;
    uiLine(c,"Load Replay",glue.large,40,66,290,22,0,2);
    // The legacy custom-game list is much shorter and lower than gluload's list.
    // Use the imported BIN's list rectangle for both clipping and touch targets.
    RectF box=replayListBounds();float right=box.right-20;
    replayOffset=Math.max(0,Math.min(replayOffset,replayMaxOffset()));
    c.save();c.clipRect(box.left,box.top,right,box.bottom);
    if(replayFiles.isEmpty())glue.small.draw(c,"No saved replays",box.left+4,box.top+8,(int)(right-box.left-8),0,2,0);
    for(int i=Math.max(0,(int)(replayOffset/22));i<replayFiles.size()&&i*22-replayOffset<box.height();i++){
      final File file=replayFiles.get(i);float y=box.top+i*22-replayOffset;
      uiLine(c,NativeReplays.label(file),glue.small,box.left+4,y,(int)(right-box.left-8),22,0,file.equals(selectedReplay)?4:2);
      add(new RectF(box.left,Math.max(box.top,y),right,Math.min(box.bottom,y+22)),()->selectReplay(file),true);
    }
    c.restore();
    drawReplayScrollbar(c,box);
    if(glue.name.equals("gluload")){
      drawReplayDetails(c,404,112,190,224);
    }else{
      // glucustm already supplies the right-hand original pInfo background.
      // Never cover it with the unrelated generic blue dialog panel.
      drawReplayDetails(c,410,58,190,244);
    }
    replayActionButton(c,"List options",44,332,164,22,this::openReplayOptions162,true);
    replayMenuAction(c,glue.name.equals("gluload")?ReplayMenuLayout160.actionId(glue.layout,true):12,"OK",this::openSelectedReplay,replayValid);
    replayMenuAction(c,glue.name.equals("gluload")?ReplayMenuLayout160.actionId(glue.layout,false):13,"Cancel",()->navigate(this::showCampaign),true);
  }

  private boolean replayBrowserKey160(int symbol) {
    if(!page.equals("replays")||(symbol!=13&&symbol!=27))return false;
    if(modal.equals("replay-options162")){resetDesktop(false);closeReplayOptions162();return true;}
    if(!modal.isEmpty())return false;
    if(pendingScreen!=null||glue==null||glue.exiting||!glue.transitionDone())return true;
    resetDesktop(false);
    if(symbol==13)openSelectedReplay();
    else navigate(this::showCampaign);
    return true;
  }

  private void openSelectedReplay() {
    if(!replayValid||selectedReplay==null)return;
    final File file=selectedReplay;
    navigate(()->startReplay(file));
  }

  private void drawReplayDetails(Canvas c,int x,int y,int width,int height) {
    c.save();c.clipRect(x,y,x+width,y+height);
    if(replayValid) {
      final int thumbnailHeight=96;
      paint.setColor(0xff05080c);c.drawRect(x+(width-96)/2f,y,x+(width+96)/2f,y+thumbnailHeight,paint);
      if(replayThumbnail!=null) {
        float scale=Math.min(96f/replayThumbnail.getWidth(),96f/replayThumbnail.getHeight());
        float w=replayThumbnail.getWidth()*scale,h=replayThumbnail.getHeight()*scale;
        RemasteredArt.draw(c, replayThumbnail,null,new RectF(x+(width-w)/2f,y+(thumbnailHeight-h)/2f,x+(width+w)/2f,y+(thumbnailHeight+h)/2f),NativeArt.mapPreviewPaint136());
      }else if(replayPreviewUnavailable)uiLine(c,"Preview unavailable",glue.small,x,y+38,width,20,1,2);
      y+=104;height-=104;
    }
    String[] rows=replayDetails.split("\n");NativeArt.Font font=glue.small;int lineHeight=14;
    if(rows.length*lineHeight>height){font=glue.tiny;lineHeight=Math.max(font.height,Math.min(12,height/Math.max(1,rows.length)));}
    // A single fitted row per player keeps all eight players below the preview.
    for(int i=0;i<rows.length&&i*lineHeight<height;i++)uiLine(c,rows[i],font,x,y+i*lineHeight,width,lineHeight,0,2);
    c.restore();
  }

  private void drawReplayScrollbar(Canvas c,RectF box) {
    float x=box.right-18,y=box.top,max=replayMaxOffset();int height=Math.round(box.height());
    glue.scrollbar(c,x,y,height,max==0?0:replayOffset/max);
    add(new RectF(x-2,y,box.right,y+16),()->replayOffset=Math.max(0,replayOffset-22),max>0);
    add(new RectF(x-2,box.bottom-16,box.right,box.bottom),()->replayOffset=Math.min(replayMaxOffset(),replayOffset+22),max>0);
    Button bar=new Button(new RectF(x-2,y+16,box.right,box.bottom-16),()->{},max>0);bar.vertical=true;
    final float travel=height-46;final long[] dragStarted={Long.MIN_VALUE};final float[] grip={0};
    bar.slider=v->{
      float maximum=replayMaxOffset(),position=v*bar.rect.height()-7;
      if(dragStarted[0]!=downAt){dragStarted[0]=downAt;float thumb=maximum>0?replayOffset/maximum*travel:0;grip[0]=Math.abs(position-thumb)<=7?position-thumb:0;}
      replayOffset=Math.max(0,Math.min(maximum,(position-grip[0])/travel*maximum));
    };
    buttons.add(bar);
  }

  private NativeArt.Font replayFont(boolean large) {
    NativeArt.Font source=page.equals("results")&&results!=null?(large?results.large:results.small)
        :page.equals("game")&&hud!=null?(large?hud.menuLarge:hud.menuSmall):glue==null?null:(large?glue.large:glue.small);
    if(source==null)return null;
    if(large){if(replayLargeSource!=source){replayLargeSource=source;replayLargeGreen=source.withShadedColor(0xff76b948);}return replayLargeGreen;}
    if(replaySmallSource!=source){replaySmallSource=source;replaySmallGreen=source.withShadedColor(0xff76b948);}return replaySmallGreen;
  }

  private void replayPanel(Canvas c,float x,float y,int width,int height) {
    paint.setColor(Color.BLACK);c.drawRect(x,y,x+width,y+height,paint);
    redBorder(c,x,y,width,height,false);redBorder(c,x+3,y+3,width-6,height-6,false);
  }

  private void replayMessage(String message) {replayNotice=message==null?"":message;modal="replay-notice";cancelGesture();}

  private void openReplayOptions162() {
    if(!page.equals("replays")||glue==null)return;
    cancelGesture();buttons.clear();menuCaptions.clear();modal="replay-options162";
  }

  private void closeReplayOptions162() {
    cancelGesture();buttons.clear();menuCaptions.clear();modal="";
  }

  private boolean drawReplayOptions162(Canvas c) {
    if(!modal.equals("replay-options162"))return false;
    if(!page.equals("replays")||glue==null){closeReplayOptions162();return true;}
    float x=(logicalWidth-416)/2f,y=86;
    // Use the same red frame, translucent backing and controls as Custom
    // Game's List options. File actions belong here, not across the backdrop.
    drawMapPopupBackground114(c,x,y,416,302);
    uiLine(c,"Replay options",glue.large,x+20,y+16,376,28,1,2);
    uiLine(c,selectedReplay==null?"No replay selected":NativeReplays.label(selectedReplay),
        glue.small,x+24,y+54,368,22,1,2);
    redButton(c,"Import Replay",x+48,y+88,320,30,()->{
      closeReplayOptions162();activity.runOnUiThread(activity::pickReplay);
    },true);
    redButton(c,"Export Replay",x+48,y+126,320,30,()->{
      if(selectedReplay==null)return;
      try{
        byte[] data=replays.read(selectedReplay);final long request=replayBrowserGeneration;
        closeReplayOptions162();activity.runOnUiThread(()->activity.saveReplay(data,this,request));
      }catch(Exception e){replayMessage("Replay could not be saved: "+e.getMessage());}
    },selectedReplay!=null);
    redButton(c,"Delete Replay",x+48,y+164,320,30,()->{
      if(selectedReplay==null)return;
      cancelGesture();buttons.clear();menuCaptions.clear();modal="replay-delete";
    },selectedReplay!=null);
    redButton(c,"Close",x+120,y+244,176,30,this::closeReplayOptions162,true);
    return true;
  }

  private boolean drawReplayDialog(Canvas c) {
    if(drawReplayOptions162(c))return true;
    if(!modal.equals("replay-delete")&&!modal.equals("replay-notice"))return false;
    boolean deleting=modal.equals("replay-delete");float x=(logicalWidth-416)/2f;
    dimBackground134(c, 0x98000000);replayPanel(c,x,126,416,222);
    NativeArt.Font heading=replayFont(true),small=replayFont(false);
    if(deleting&&heading!=null)uiLine(c,"Delete replay?",heading,x+16,142,384,26,1,2);
    String message=deleting?(selectedReplay==null?"":NativeReplays.label(selectedReplay)):replayNotice;
    c.save();c.clipRect(x+28,178,x+388,262);
    NativeArt.Font messageFont=deleting?small:heading;
    if(messageFont!=null&&messageFont.lines(message,360).size()>4)messageFont=small;
    if(messageFont!=null)messageFont.draw(c,message,x+28,178,360,deleting?0:1,2,20);else fallback(c,message,x+28,178,14,0xffc5cce3);
    c.restore();
    if(deleting){
      replayButton(c,"Delete",x+28,282,160,28,()->{try{replays.delete(selectedReplay);refreshReplays();openReplayOptions162();}catch(Exception e){replayMessage(e.getMessage());}},selectedReplay!=null);
      replayButton(c,"Cancel",x+228,282,160,28,this::openReplayOptions162,true);
    }else replayButton(c,"OK",x+128,282,160,28,()->modal="",true);
    return true;
  }

  void replayImportProgress(String message) {
    synchronized(replayImportProgressLock) {
      pendingReplayImportProgress=message==null?"Importing replays...":message;
      if(replayImportProgressQueued)return;
      replayImportProgressQueued=true;
    }
    enqueue(()->{
      String current;
      synchronized(replayImportProgressLock) {
        current=pendingReplayImportProgress;replayImportProgressQueued=false;
      }
      if(!page.equals("replays"))return;
      if(modal.equals("replay-notice")){replayNotice=current;replayImportProgressShown=true;}
      else if(modal.isEmpty()&&!replayImportProgressShown) {
        replayImportProgressShown=true;replayMessage(current);
      }
    });
  }

  void replayImported(String issue){enqueue(()->{replayImportProgressShown=false;if(page.equals("replays")){refreshReplays();if(issue!=null)replayMessage(issue);}});}

  private void saveCurrentReplay() {
    try{
      byte[] bytes=NativeBridge.replay();replaySaveScreen=results;final long request=++replaySaveRequest;
      activity.runOnUiThread(()->activity.recordReplay(bytes,this,request));
    }catch(Exception e){replayMessage("Replay could not be saved: "+e.getMessage());}
  }

  void replayRecorded(long request,String message) {
    enqueue(()->{if(request==replaySaveRequest&&page.equals("results")&&results==replaySaveScreen){
      final NativeResults savedScreen=replaySaveScreen;
      replayAcknowledgement=()->{if(page.equals("results")&&results==savedScreen)replayMessage(message);};
    }});
  }

  void replayExported(long request,String message) {
    enqueue(()->{replayAcknowledgement=()->{if(page.equals("replays")&&request==replayBrowserGeneration)replayMessage(message);};});
  }

  private void presentReplayAcknowledgement() {
    if(replayAcknowledgement!=null&&modal.isEmpty()){Runnable notice=replayAcknowledgement;replayAcknowledgement=null;notice.run();}
  }

  private void startReplay(File file) {
    if(!requireCurrentImports160())return;
    if(file==null)return;
    try {
      byte[] bytes=replays.read(file);selectReplay(file);if(!replayValid)return;
      if(!replayGame)replayReturnExpansion=expansion;
      closeGlue();closeNearby();closeBriefMovies();if(hud!=null){hud.close();hud=null;}
      prepareBattlefield204();
      NativeBridge.replayOpen(bytes);statisticsSession195=null;replayGame=true;observerStatsAt159=-1;replayMapControls105=false;activeGame=true;replayControlRevision100=-1;replaySeeking=false;
      observerStats159=null;observerStatsAt159=-1;
      playingReplay=file;expansion=replayExpansion;campaign=null;currentMission=null;missionCode=0;
      if(replayMapSettings){campaign=new NativeCampaign(NativeBridge.replayScenario(bytes),replayRecordedPlayer,true);campaign.enterReplay();}
      int view=replayPlayers.indexOf(replayRecordedPlayer);missionRace=view<0?1:replayRaces.get(view);if(missionRace>2)missionRace=1;
      multiplayerGame=false;multiplayerSaves=false;lastOutcome=0;errorSeq=-1;commandError="";
      releaseSavedMap();activeMapSource=null;
      hud=createHud(missionRace);page="game";modal="";startupTips=false;instant=false;
      resizeWorld();syncControls();renderWorld132(world,0,clock);NativeBridge.sound(null,62,false);
      music("game");accumulator=0;lastTime=0;cancelGesture();
    }catch(Exception e){showReplays();replayMessage(e.getMessage());}
  }

  private void replayMenuAction(Canvas c,int id,String label,Runnable action,boolean enabled) {
    NativeArt.Widget widget=glue.layout.get(id);
    if(widget==null||!glue.labelVisible(id))return;
    // Keep the original OK/Cancel artwork, hit box and font metrics intact.
    boolean available=enabled&&action!=null&&pendingScreen==null;
    queueMenuButtonVisual(widget.hit(),action,available,enabled&&action!=null,MenuLabels.forWidget(glue.name,id,widget,label),
        shown->glue.labelCaption(c,id,shown,enabled&&action!=null));
  }

  private void replayButton(Canvas c,String label,float x,float y,int width,int height,Runnable action,boolean enabled) {
    replayButton(c,label,x,y,width,height,action,enabled,true);
  }

  private void replayActionButton(Canvas c,String label,float x,float y,int width,int height,Runnable action,boolean enabled) {
    replayButton(c,label,x,y,width,height,action,enabled,false);
  }

  private void replayButton(Canvas c,String label,float x,float y,int width,int height,Runnable action,boolean enabled,boolean navigation) {
    if(page.equals("replays")&&glue!=null){
      // All file actions need the same filled, beveled frame as the original
      // Delete control; bare rectangles disappear into the background scenery.
      if(!ReplayMenuLayout160.drawAction161(c,glue,x,y,width,height)) {
        paint.setColor(0x99000000);c.drawRect(x,y,x+width,y+height,paint);
        redBorder(c,x,y,width,height,false);
      }
      NativeArt.Font font=glue.button;
      queueMenuButton(new RectF(x,y,x+width,y+height),action,enabled,label,navigation,shown->{
        int layoutWidth=NativeGlue.labelWidth(font,shown,width-8,height);
        int textHeight=font.lines(shown,layoutWidth).size()*font.height;
        c.save();c.clipRect(x+4,y,x+width-4,y+height);
        c.translate(x+4,y+(height-textHeight)/2f);c.scale((width-8)/(float)layoutWidth,1);
        font.draw(c,shown,0,0,layoutWidth,1,menuColor(x,y,width,height,enabled),0);c.restore();
      });return;
    }
    paint.setColor(Color.BLACK);c.drawRect(x,y,x+width,y+height,paint);
    boolean hot=pressed!=null&&pressed.rect.contains(x+width/2f,y+height/2f);
    redBorder(c,x,y,width,height,hot&&enabled);
    final NativeArt.Font large=replayFont(true),small=replayFont(false);
    queueMenuButton(new RectF(x,y,x+width,y+height),action,enabled,label,navigation,
        shown->{NativeArt.Font font=large!=null&&large.measure(shown)>width-8?small:large;
          if(font!=null){
            int labelWidth=Math.max(width-8,font.measure(shown));
            c.save();c.clipRect(x+4,y,x+width-4,y+height);c.translate(x+4,y);
            c.scale((width-8)/(float)labelWidth,1);
            uiLine(c,shown,font,0,0,labelWidth,height,1,enabled?hot?4:3:5);c.restore();
          }else fallbackMenu(c,shown,x+4,y,width-8,height,enabled?3:5);});
  }

  private void seekReplay(float value) {
    if(!replayGame)return;
    NativeBridge.replaySeek(Math.round(Math.max(0,Math.min(1,value))*NativeBridge.value(26,0)));
    clearReplayPresentation();
    replaySeeking=NativeBridge.value(28,0)!=0;accumulator=0;
    if(!replaySeeking&&campaign!=null)campaign.poll();
  }

  private void clearReplayPresentation() {
    if(campaign!=null)campaign.enterReplay();leaderboardWire="";leaderboard=null;
  }

  private boolean replayMapControls105;
  private int customRaceBeforeObserver159=-1;
  private void setObserverRole159(MatchSetup setup,boolean enabled){
    if(enabled&&!setup.localObserver159){customRaceBeforeObserver159=customRace;if(customRace>=0)setup.races[0]=customRace;}
    setup.setLocalObserver159(enabled);
    if(!enabled)customRace=customRaceBeforeObserver159;
    rememberMatchChoices161(setup);
    buttons.clear();
  }
  private void openLocalRace159(){
    if(!page.equals("custom")||multiplayerSetup||customSetup.useMapSettings)return;
    modal="local-race159";buttons.clear();
  }
  private boolean drawLocalRace159(Canvas c){
    if(!modal.equals("local-race159"))return false;
    if(!page.equals("custom")||multiplayerSetup||customSetup.useMapSettings||glue==null){modal="";return true;}
    float x=(logicalWidth-320)/2f;
    drawMapPopupBackground114(c,x,82,320,296);
    uiLine(c,"Local player",glue.large,x+24,98,272,28,1,2);
    String[] choices={"Random","Zerg","Terran","Protoss","Observer"};
    for(int i=0;i<choices.length;i++){
      final int choice=i;
      redButton(c,choices[i],x+28,130+i*36,264,28,()->{
        if(choice==4)setObserverRole159(customSetup,true);
        else {if(customSetup.localObserver159)setObserverRole159(customSetup,false);customRace=choice-1;if(customRace>=0)customSetup.races[0]=customRace;}
        modal="";buttons.clear();
      },true);
    }
    redButton(c,"Cancel",x+72,338,176,28,()->{modal="";buttons.clear();},true);
    return true;
  }
  private ObserverStats159 observerStats159;
  private double observerStatsAt159=-1;
  private int observerStatsFrame159=-1,observerStatsView159=-2,observerDetail159=-1,observerProductionPage159;
  private boolean localObserver159(){return activeGame&&!replayGame&&NativeBridge.value(64,0)!=0;}
  private boolean defeatedObserver169(){return activeGame&&!replayGame&&multiplayerGame&&NativeBridge.value(70,0)!=0;}
  private boolean spectating159(){return replayGame||localObserver159()||defeatedObserver169();}
  private int observerView159(){return NativeBridge.value(replayGame?27:65,0);}
  private void openObserverStatistics159(){
    if(!spectating159())return;
    cancelGesture();closeChat();resetDesktop(false);observerStatsAt159=-1;
    observerDetail159=observerView159();observerProductionPage159=0;modal="observer-stats159";
  }
  private void refreshObserverStatistics159(){
    int frame=NativeBridge.value(8,0),view=observerView159();
    if(observerStatsAt159>=0&&view==observerStatsView159&&frame>=observerStatsFrame159
        &&(frame==observerStatsFrame159||clock-observerStatsAt159<250))return;
    observerStatsAt159=clock;observerStatsFrame159=frame;observerStatsView159=view;
    try{observerStats159=ObserverStats159.parse(NativeBridge.text(21));}
    catch(RuntimeException invalid){observerStats159=null;}
    if(observerStats159!=null&&(observerDetail159<0||observerStats159.player(observerDetail159)==null))
      observerDetail159=observerStats159.players.isEmpty()?-1:observerStats159.players.get(0).slot;
  }
  private void setObserverView159(int owner){
    if(!spectating159())return;
    NativeBridge.command(replayGame?31:49,owner,0,0,0);
    if(replayGame){clearReplayPresentation();if(campaign!=null&&!replaySeeking)campaign.poll();}
    int race=NativeBridge.value(78,0);
    if(race!=missionRace){missionRace=race;hud.close();hud=createHud(race);music("game");}
    observerStatsAt159=-1;observerDetail159=owner;observerProductionPage159=0;buttons.clear();
  }
  private void drawObserverControls159(Canvas c){
    float x=logicalWidth-156;
    replayPanel(c,x,348,154,130);
    uiLine(c,"Observer",replayFont(true),x+6,355,142,26,1,2);
    int view=observerView159();
    replayActionButton(c,view<0?"All players":"Player "+(view+1),x+6,391,142,30,()->{
      int mask=NativeBridge.value(66,0),next=-1;
      for(int i=observerView159()+1;i<8;i++)if((mask&(1<<i))!=0){next=i;break;}
      setObserverView159(next);
    },true);
    replayActionButton(c,"Statistics",x+6,434,142,30,this::openObserverStatistics159,true);
  }
  private String observerProductionName159(ObserverStats159.Production item){
    String fallback=(item.kind==1?"Unit ":item.kind==2?"Research ":"Upgrade ")+item.id;
    return item.kind==1?hud.unitName(item.id,fallback):hud.string(item.labelIndex-1,fallback);
  }
  private String observerPlayerName159(ObserverStats159.Player player){
    // Replay roster bytes were decoded using the archive's text encoding when
    // the file was opened. text21 contains ASCII fallbacks, never those raw
    // legacy bytes through JNI's modified-UTF-8 string boundary.
    String decoded=replayGame?replayNames.get(player.slot):null;
    if(decoded!=null&&!decoded.isEmpty())return decoded;
    return player.name.isEmpty()?"Player "+(player.slot+1):player.name;
  }
  private boolean drawObserverStatistics159(Canvas c){
    if(!modal.equals("observer-stats159"))return false;
    if(!spectating159()){modal="";return true;}
    refreshObserverStatistics159();
    float x=(logicalWidth-588)/2f;
    dimBackground134(c,0x70000000);replayPanel(c,x,24,588,432);
    uiLine(c,"Statistics",hud.menuLarge,x+16,34,556,26,1,2);
    ObserverStats159 snapshot=observerStats159;
    if(snapshot==null){uiLine(c,"Statistics unavailable",hud.menuSmall,x+16,100,556,30,1,2);}
    else {
      final int[] cols={30,192,267,338,430,500},widths={156,70,66,86,66,66};
      String[] labels={"Player","Minerals","Gas","Supply","Workers","Army"};
      for(int i=0;i<labels.length;i++)uiLine(c,labels[i],hud.menuTiny,x+cols[i],69,widths[i],18,i==0?0:1,2);
      for(int i=0;i<snapshot.players.size();i++){
        final ObserverStats159.Player player=snapshot.players.get(i);float y=89+i*23;
        if(player.slot==observerDetail159){paint.setColor(0xff18351a);c.drawRect(x+12,y,x+576,y+22,paint);}
        paint.setColor(lobbyColorArgb(player.color));c.drawRect(x+16,y+7,x+25,y+16,paint);
        String[] values={observerPlayerName159(player),Integer.toString(player.minerals),Integer.toString(player.gas),player.supply(),Integer.toString(player.workers),Integer.toString(player.army)};
        for(int col=0;col<values.length;col++)hud.singleLine137(c,hud.menuSmall,values[col],x+cols[col],y+3,widths[col],2);
        add(new RectF(x+12,y,x+576,y+22),()->{observerDetail159=player.slot;observerProductionPage159=0;},true);
      }
      ObserverStats159.Player selected=snapshot.player(observerDetail159);
      if(selected!=null){
        String name=observerPlayerName159(selected);
        hud.singleLine137(c,hud.menuSmall,PortText.text("Production")+" · "+name,x+16,280,replayGame?424:556,2);
        if(replayGame)hud.singleLine137(c,hud.menuSmall,NativeBridge.value(72,selected.slot)+" APM",x+452,280,120,2);
        List<ObserverStats159.Production> items=snapshot.production(selected.slot);
        int pages=Math.max(1,(items.size()+3)/4);
        observerProductionPage159=Math.max(0,Math.min(pages-1,observerProductionPage159));
        if(items.isEmpty())uiLine(c,"No production in progress",hud.menuSmall,x+16,315,556,24,0,2);
        for(int i=observerProductionPage159*4;i<items.size()&&i<(observerProductionPage159+1)*4;i++){
          ObserverStats159.Production item=items.get(i);float y=304+(i%4)*25;
          Bitmap icon=hud.icon(item.icon,0);if(icon!=null)RemasteredArt.draw(c,icon,null,new RectF(x+16,y,x+36,y+20),NativeArt.PIXELS);
          String label=observerProductionName159(item);
          if(item.active>1)label+=" ×"+item.active;
          if(item.queued>0)label+=" (+"+item.queued+" "+PortText.text("queued")+")";
          hud.singleLine137(c,hud.menuSmall,label,x+42,y+2,382,2);
          if(item.active>0){
            float left=x+436,right=x+564;
            paint.setColor(0xff172218);c.drawRect(left,y+4,right,y+15,paint);
            paint.setColor(0xff41bd38);c.drawRect(left,y+4,left+(right-left)*item.progress(),y+15,paint);
          }else uiLine(c,"Queued",hud.menuTiny,x+436,y,128,20,1,2);
        }
        replayActionButton(c,"<",x+172,419,36,25,()->observerProductionPage159--,observerProductionPage159>0);
        uiLine(c,(observerProductionPage159+1)+" / "+pages,hud.menuSmall,x+212,419,88,25,1,2);
        replayActionButton(c,">",x+304,419,36,25,()->observerProductionPage159++,observerProductionPage159+1<pages);
      }
    }
    replayActionButton(c,"Close",x+430,419,142,25,()->modal="",true);
    return true;
  }
  private boolean cancelLocalCommand191(NativeHud.Hit hit){
    if(hit==null||!hit.localCancel191)return false;
    if(spectating159())return true;
    // Resolve queued selection/input before inspecting the native command page.
    renderWorld132(world,0,clock);
    // The HUD creates this button locally; it has no native row/token. Only
    // cancel a live submenu/placement, so a stale hit cannot cancel production.
    String card=NativeBridge.text(0);
    if(NativeBridge.value(0,0)==2||card.startsWith("Build\t")||card.startsWith("Advanced Build\t")){
      NativeBridge.command(2,27,41,0,0);
      placement=false;hint="";commandHover.cancel();
      renderWorld132(world,0,clock);
    }
    return true;
  }
  private boolean activateCardCommand105(NativeHud.Hit hit){
    if(hit==null||hit.fields==null)return false;
    if(localObserver159()||replayGame&&!replayMapControls105)return true;
    if(cancelLocalCommand191(hit))return true;
    String[] fields=hit.fields;
    if(fields.length<3||fields[0]==null)return true;
    if(!replayGame&&!fields[0].isEmpty()&&fields.length<19)return true;
    boolean authored=false;
    if(fields.length>18){
      try{
        int slot=Integer.parseInt(fields[18]);
        if(slot < -1||slot>=9)return true;
        authored=slot>=0;
      }catch(NumberFormatException ignored){return true;}
    }
    // Authored buttons may share a shortcut (including a page and a purchase).
    // Pointer clicks identify the exact row; physical shortcuts keep their
    // existing native handling. Unbound rows and replay controls use this too.
    // Escape is shared by placement, targeting, queues and construction.
    // Use the displayed action's token so a stale tap cannot cancel another job.
    if(!replayGame&&!authored&&!fields[0].isEmpty()&&!"\u001b".equals(fields[0]))return false;
    if(fields.length<18)return true;
    try{
      int index=Integer.parseInt(fields[16]),token=Integer.parseInt(fields[17]);
      if(index<0||token<=0)return true;
      if(!replayGame&&authored){
        hud.gridHotkeys=desktopSettings.gridHotkeys;
        hint="0".equals(fields[2])?hud.hint(hit):"";
        hintSupplyRace=NativeHud.number(fields,15,hud.race);
        hintUntil=clock+2400;
      }
      NativeBridge.command(35,index,token,0,0);
      if(!replayGame)renderWorld132(world,0,clock);
    }catch(NumberFormatException ignored){}
    return true;
  }
  private boolean replayMapHotkey105(int symbol){
    if(!replayGame||!replayMapControls105||hud==null)return false;
    if(desktopSettings.gridHotkeys){
      int slot=DesktopSettings.gridSlot(symbol);
      return slot>=0&&activateCardCommand105(hud.commandHitForSlot(slot,NativeBridge.text(0),NativeBridge.value(1,0)));
    }
    NativeHud.Hit match=null;
    for(NativeHud.Hit hit:hud.hits)if(hit.fields!=null&&!hit.fields[0].isEmpty()&&Character.toLowerCase(hit.fields[0].charAt(0))==symbol){
      if(match!=null)return false;match=hit;
    }
    return activateCardCommand105(match);
  }
  private void drawReplayControls(Canvas c) {
    float x=logicalWidth-156;
    boolean authored=NativeBridge.value(41,0)!=0&&NativeBridge.text(0).indexOf('\n')>=0;
    if(!authored)replayMapControls105=false;
    if(authored)replayActionButton(c,replayMapControls105?"Replay controls":"Map controls",x+6,320,142,21,()->{replayMapControls105=!replayMapControls105;buttons.clear();},true);
    if(replayMapControls105)return;
    int frame=NativeBridge.value(8,0),end=NativeBridge.value(26,0);
    boolean seeking=NativeBridge.value(28,0)!=0;int target=seeking?NativeBridge.value(29,0):frame;
    replayPanel(c,x,348,154,130);
    uiLine(c,seeking?PortText.text("Seeking…")+" "+replayTime(frame)+" / "+replayTime(target):replayTime(frame)+" / "+replayTime(end),replayFont(false),x+6,352,142,18,1,2);
    // Pixel rail and hollow grip; its endpoints are identical to the touch scale.
    float left=x+13,right=x+141,center=left+(end>0?target/(float)end:0)*(right-left);
    paint.setColor(0xff861414);c.drawRect(left,377,right,378,paint);c.drawRect(left,382,right,383,paint);
    c.drawRect(left,377,left+1,383,paint);c.drawRect(right-1,377,right,383,paint);
    paint.setColor(0xffd92b24);c.drawRect(left,379,left+(end>0?frame/(float)end:0)*(right-left),381,paint);
    paint.setColor(Color.BLACK);c.drawRect(center-5,375,center+6,385,paint);
    int cx=Math.round(center);paint.setColor(0xffd92b24);
    c.drawRect(cx-3,373,cx+4,374,paint);c.drawRect(cx-3,386,cx+4,387,paint);
    for(int row=-6;row<=5;row++){int inset=Math.abs(row)>=5?2:Math.abs(row)>=3?1:0;
      c.drawRect(cx-6+inset,380+row,cx-5+inset,381+row,paint);c.drawRect(cx+6-inset,380+row,cx+7-inset,381+row,paint);}
    Button seek=new Button(new RectF(left,370,right,390),()->{},end>0);seek.slider=this::seekReplay;buttons.add(seek);
    replayActionButton(c,NativeBridge.value(46,0)!=0?"Play":"Pause",x+6,398,92,21,()->NativeBridge.command(41,0,0,0,0),true);
    replayActionButton(c,ReplayPacing100.label(NativeBridge.value(47,0),NativeBridge.value(48,0)),x+104,398,44,21,()->{NativeBridge.command(41,3,0,0,0);accumulator=0;},true);
    int owner=NativeBridge.value(27,0);
    replayActionButton(c,owner<0?"Everyone":"Player "+(owner+1),x+6,425,142,21,()->{
      int at=replayPlayers.indexOf(NativeBridge.value(27,0))+1;
      NativeBridge.command(31,at>=replayPlayers.size()?-1:replayPlayers.get(at),0,0,0);
      clearReplayPresentation();if(campaign!=null&&!replaySeeking)campaign.poll();
      int viewRace=NativeBridge.value(78,0);
      if(missionRace!=viewRace){missionRace=viewRace;hud.close();hud=createHud(missionRace);music("game");}
    },true);
    replayActionButton(c,"Statistics",x+6,452,142,21,this::openObserverStatistics159,true);
  }

  private void showCampaign() {
    if(replayGame)expansion=replayReturnExpansion;replayGame=false;
    multiplayerSaves=false;multiplayerGame=false;
    closeNearby();
    NativeBridge.endGame();
    activeGame = false;
    campaign = null;
    closeBriefMovies();
    if (hud != null) {
      hud.close();
      hud = null;
    }
    music("title");
    screen("campaign", expansion ? "gluexpcmpgn" : "glucmpgn", "palcs", true);
  }

  private void stopMenuCues225() {
    for (int channel=56; channel<=61; channel++) NativeBridge.sound(null,channel,false);
  }

  private void startScoreCount() {
    stopMenuCues225();
    results.rank225();
    results.tally = new ResultTally224(results.rows, results.tab);
    if (results.tally.hasColumnScore) sfx("scorefill");
  }

  private void selectResultsTab(int tab) {
    if (results.tab == tab) return;
    results.tab = tab;
    startScoreCount();
  }

  private void tickScoreCount(double dt) {
    if (page.equals("results") && results != null && !results.exiting && results.tally != null
        && results.tally.advance(dt)) {
      stopMenuCues225();
      sfx("scorefillend");
    }
  }

  private void sfx(String name) {
    if (muted || effects <= 0) return;
    try {
      byte[] b =
          art.read(
              "sound/"
                  + (name.equals("button") || name.equals("youwin") || name.equals("youlose")
                      ? "misc/"
                      : "glue/")
                  + name
                  + ".wav");
      if (b != null) NativeBridge.sound(b,
          name.equals("youwin") || name.equals("youlose") ? 59
          : name.equals("swishlock") ? 60 : name.startsWith("swish") ? 58 : name.startsWith("scorefill") ? 57
          : name.equals("mouseover") ? 56 : 61, name.equals("scorefill"));
    } catch (Exception e) {
      failure = "Sound: " + e.getMessage();
    }
  }

  private void startTitleAudio201() {
    if (launchCover199) audio = activity.launchMusic201.take(() -> enqueue(this::syncAudio));
    if (audio == null) {
      LaunchTiming205.note("Audio", "Renderer initialized a new audio output");
      startAudio197();
      return;
    }
    LaunchTiming205.note("Audio", "Renderer adopted title audio already in use");
    currentMusicPath = LaunchMusic201.TRACK;
    musicPhase = "title";
    currentMusicExpansion = expansion;
    syncAudio();
  }

  private void startAudio197() {
    // Start with saved gains and the retained mixer paused. The new output
    // thread can request its first PCM block as soon as the constructor runs.
    syncAudio();
    audio = new NativeAudio(activity, () -> enqueue(this::syncAudio));
    audio.foreground(foreground);
    syncAudio();
  }

  private void music(String phase) { musicRace162(phase,missionRace); }

  private void musicRace162(String phase,int presentationRace) {
    presentationRace=Math.max(0,Math.min(2,presentationRace));
    boolean newSequence = !musicPhase.equals(phase) || musicMissionCode != missionCode;
    musicMissionCode = missionCode;
    musicPhase = phase;
    // Classic BroodWar.mpq stores the expansion theme followed by the original
    // first theme in race1.wav for ALL three races. Playing each complete file
    // before race2/race3 gives four themes per loop in campaigns, custom games
    // and Nearby matches; adding StarCraft race1 again would duplicate it.
    String race = new String[] {"zerg", "terran", "protoss"}[presentationRace],
        prefix = new String[] {"z", "t", "p"}[presentationRace];
    boolean separate = false;
    if (expansion && phase.equals("game")) {
      Boolean known = separateMusicThemes140.get(race);
      if (known == null) {
        try { known = NativeBridge.asset(6, "music/" + race + "4.wav") != null; }
        catch (RuntimeException unavailable) { known = false; }
        separateMusicThemes140.put(race, known);
      }
      separate = known;
    }
    if (newSequence) {
      musicIndex = 0;
      radioFreeZerg223=false;
      if (phase.equals("game") && missionCode > 0 && currentMission != null) {
        try {
          musicIndex = MusicThemes.campaignSequenceIndex(art.read("arr/mapdata.dat"),
              NativeArt.tbl(art.read("arr/mapdata.tbl")), currentMission.optString("prefix"),
              presentationRace, expansion, separate);
        } catch (RuntimeException unavailable) {
          // Retain the first race theme when optional campaign tables are unreadable.
        }
      }
    }
    String name =
        "music/"
            + (phase.equals("title")
                ? "title"
                : phase.equals("briefing")
                    ? prefix + "rdyroom"
                    : phase.equals("victory")
                        ? prefix + "vict"
                        : phase.equals("defeat") ? prefix + "defeat" : race + musicTrack140(musicIndex, expansion, separate))
            + ".wav";
    boolean radio = phase.equals("game") && radioFreeZerg223;
    if (radio) name = "music/radiofreezerg.wav";
    // The title track continues across front-end expansion changes. Other
    // phases still reload the matching game's archive, even for the same path.
    if (name.equals(currentMusicPath) && (phase.equals("title") || expansion == currentMusicExpansion)
        && NativeBridge.playing(63)) return;
    // The table lookup is cheap. Only read the actual track when selected.
    // Keep the normal theme and its position if neither bundle can play it.
    if (radio) {
      for (int slot : new int[]{6, 5}) {
        try {
          byte[] track = NativeBridge.asset(slot, name);
          if (track == null || track.length == 0) continue;
          NativeBridge.music224(track, false, false, false);
          currentMusicPath = name;
          currentMusicExpansion = expansion;
          musicThemeBoundary = 0;
          return;
        } catch (RuntimeException unreadable) {
          // An unreadable Brood War copy need not block a valid base copy.
        }
      }
      radioFreeZerg223 = false;
      radioUnreadable262 = true;
      return;
    }
    currentMusicPath = name;
    currentMusicExpansion = expansion;
    musicThemeBoundary = 0;
    try {
      byte[] b = expansion ? NativeBridge.asset(6, name) : null;
      if (b != null && !separate && phase.equals("game") && name.matches("music/(terran|zerg|protoss)1\\.wav")) {
        Integer boundary = musicThemeStarts.get(name);
        if (boundary == null) {
          try { boundary = MusicThemes.appendedThemeMs(b, NativeBridge.asset(5, name)); }
          catch (Exception ignored) { boundary = 0; } // A reference file must not block valid music.
          musicThemeStarts.put(name, boundary);
        }
        musicThemeBoundary = boundary;
      }
      if (b == null) b = NativeBridge.asset(5, name);
      if (b != null) {
        boolean fade=phase.equals("briefing") || phase.equals("victory") && presentationRace!=2
            || phase.equals("defeat") && presentationRace==0;
        NativeBridge.music224(b,!phase.equals("game") && !phase.equals("victory") && !phase.equals("defeat"),
            fade, phase.equals("briefing"));
      }
      else NativeBridge.sound(null, 63, false);
    } catch (Exception e) {
      failure = "Music: " + e.getMessage();
    }
  }

  static int musicTrack140(int index, boolean expansion, boolean separate) {
    // Modern installations keep the Brood War theme in race4. Original MPQs
    // retain their combined first track and the existing three-file loop.
    return expansion && separate ? (Math.floorMod(index, 4) + 3) % 4 + 1
        : Math.floorMod(index, 3) + 1;
  }

  private void advanceMusic() {
    if (!page.equals("movie") && musicPhase.equals("game") && !muted && music > 0 && !NativeBridge.playing(63)) {
      if(radioFreeZerg223){radioFreeZerg223=false;musicIndex=Boolean.TRUE.equals(separateMusicThemes140.get("zerg"))?1:0;}
      else musicIndex++;
      music("game");
    }
  }

  private boolean canNextMusicTrack() {
    return musicPhase.equals("game") && !muted && music > 0
        && NativeBridge.playing(63);
  }

  private boolean canRadio223() {
    return page.equals("game") && expansion && scrClient200==null && (nearby==null || nearby.closed)
        && !radioUnreadable262 && NativeBridge.radioAvailable223();
  }
  private void toggleRadio223() {
    if (!radioFreeZerg223 && !canRadio223()) return;
    radioFreeZerg223=!radioFreeZerg223;
    if(!radioFreeZerg223)musicIndex=Boolean.TRUE.equals(separateMusicThemes140.get("zerg"))?1:0;
    music("game");
  }

  private void nextMusicTrack() {
    if (!canNextMusicTrack()) return;
    if(radioFreeZerg223){toggleRadio223();return;}
    // Brood War's first WAV contains two complete themes. Skip to the verified
    // second theme before moving to race2/race3; natural playback stays intact.
    double position = NativeBridge.soundPosition(63);
    if (musicThemeBoundary > 0 && position >= 0 && position < musicThemeBoundary)
      NativeBridge.seekSound(63, musicThemeBoundary);
    else { musicIndex++; music("game"); }
  }

  private void drawSoundSettings(Canvas c, float x, float y) {
    toggle(c, "Mute all sound", muted, x + 26, y + 60, () -> {muted = !muted; saveSettings();});
    slider(c, "Effects", effects, x + 26, y + 120, v -> {effects = v; saveSettings();});
    slider(c, "Music", music, x + 26, y + 180, v -> {music = v; saveSettings();});
    toggle(c, "Show subtitles", showSubtitles, x + 26, y + 222, () -> {
      showSubtitles = !showSubtitles;
      NativeBridge.command(55, showSubtitles ? 1 : 0, 0, 0, 0);
      saveSettings();
    });
    menuActionButton(c, "Next track", x + 26, y + 250, 320, 26, this::nextMusicTrack, canNextMusicTrack());
    String[] labels={"Unit ready and attack alerts","Unit responses","Building selection sounds"};
    for(int i=0;i<labels.length;i++){
      final int bit=1<<i;
      toggle(c,labels[i],(soundFlags223&bit)!=0,x+26,y+282+30*i,()->{soundFlags223^=bit;saveSettings();});
    }
  }

  private final GamePacing97.Engine eudPacing=new GamePacing97.Engine(){
    public int frameMs(int index){return NativeBridge.value(44,index);}
    public void step(){NativeBridge.step();}
  };

  private void tick(double dt) {
    syncAudio();
    advanceLists(dt);
    advanceGamepad(dt);
    advanceDesktop(dt);
    if ((modal.startsWith("gamepad") || modal.equals("control-desktop")) && !page.equals("game")) {
      if (page.equals("movie")) cinematicStart += dt;
      return;
    }
    if (page.equals("movie")
        && cinematic != null
        && cinematic.cinematicFinished144(clock - cinematicStart)) {
      finishCinematic();
      return;
    }
    if (pendingScreen != null && (page.equals("results") && results != null
        ? results.exiting && results.slideFinished()
        : glue != null && glue.transitionDone())) {
      Runnable next = pendingScreen;
      pendingScreen = null;
      next.run();
      return;
    }
    tickScoreCount(dt);
    if (page.equals("results") && results != null && !results.exiting && !results.enterSoundPlayed) {
      results.enterSoundPlayed = true;
      sfx("swishin");
    }
    if (page.equals("results") && results != null && results.ready() && !slideLocked) {
      slideLocked = true; sfx("swishlock"); startScoreCount();
    }
    if (glue != null && glue.slide && !glue.exiting && !glue.enterSoundPlayed) {
      glue.enterSoundPlayed = true;
      sfx("swishin");
    }
    if (glue != null && glue.slide && !glue.exiting && !slideLocked && glue.transitionDone()) {
      slideLocked = true;
      sfx("swishlock");
    }
    if (page.equals("briefing") && campaign != null && modal.isEmpty() && pendingScreen == null
        && !(nearby != null && nearby.briefing140 && nearby.briefingReady140)
        && (glue == null || glue.transitionDone())) campaign.tick(dt);
    if (page.equals("story")) {
      if (remasteredStory != null) {
        if (remasteredStory.tick(dt)) finishStory127();
      } else {
        storyTime += dt;
        if (storyIndex < story.size()) {
          StoryPage current=story.get(storyIndex);
          double duration=current.duration;
          if(RemasteredArt.enabled()&&current.caption137!=null)
            duration=Math.max(duration,current.caption137.readingDuration());
          if(storyTime>duration+800)nextStory();
        }
      }
    }
    if(nearby!=null&&nearby.playing&&!page.equals("game"))nearby.tick(dt);
    if (activeGame && page.equals("game")) {
      int replaySpeed100=replayGame?NativeBridge.value(47,0):6;
      int replayMultiplier100=replayGame?NativeBridge.value(48,0):1;
      if(replayGame){int revision=NativeBridge.value(49,0);if(revision!=replayControlRevision100){accumulator=0;replayControlRevision100=revision;}}
      double replayBase100=ReplayPacing100.baseInterval(replaySpeed100);
      double replayRate100=ReplayPacing100.rate(replaySpeed100,replayMultiplier100);
      boolean paused = scrClient200!=null ? NativeBridge.value(54,0)!=0 : (gameModalPauses151() || replayGame && NativeBridge.value(46,0)!=0 || !replayGame && NativeBridge.value(54,0)!=0);
      if(paused)observeCampaignPause219();
      NativeBridge.command(6, paused ? 1 : 0, 0, 0, 0);
      try {
        int steps = 0;
        // Solo camera input must be collected before a trigger can CenterView.
        if (nearby==null)advanceCamera(dt);
        if(scrClient200!=null)accumulator=0;
        else if (nearby!=null) {nearby.tick(dt);} else if (!paused && !replaySeeking) {
          accumulator += dt;
          if (NativeBridge.value(41,0)!=0) {
            accumulator=GamePacing97.advance(accumulator,replayGame?replayBase100:speed,replayGame?replayRate100:1,eudPacing);
          } else {
            double interval=replayGame?replayBase100/replayRate100:speed;
            while (accumulator >= interval && steps < 32) {accumulator-=interval;steps++;}
          }
        } else accumulator = 0;
        if (nearby!=null)advanceCamera(dt);
        if(presentPass198 || !replayGame)renderWorld132(world, steps, clock);
        else for(int n=0;n<steps;n++)NativeBridge.step();
      }
      catch(RuntimeException playbackFailure){if(!replayGame)throw playbackFailure;showReplays();replayMessage("Replay could not be played: "+playbackFailure.getMessage());return;}
      updateClock225();
      boolean replaySeekCompleted=false;
      if(replayGame){boolean seeking=NativeBridge.value(28,0)!=0;replaySeekCompleted=replaySeeking&&!seeking;
        if(replaySeekCompleted){accumulator=0;clearReplayPresentation();}replaySeeking=seeking;
        if(!seeking&&NativeBridge.value(8,0)>=NativeBridge.value(26,0))NativeBridge.command(41,4,0,0,0);}
      if (campaign != null && (!paused||replaySeekCompleted) && (!replayGame||!replaySeeking)) campaign.poll();
      String[] error = NativeBridge.text(8).split("\t", 2);
      if (error.length > 1) {
        int n = Integer.parseInt(error[0]);
        if (n != errorSeq) {
          errorSeq = n;
          // EUD status rows use the engine deadline, including direct edits
          // and rewind. Local-only placement feedback keeps its short timer.
          commandError = NativeBridge.value(43,0)==1 ? "" : error[1];
          commandErrorUntil = clock + NativeBridge.value(77,0);
          hint = ""; hintUntil = 0;
        }
      }
      int outcome = replayGame?0:NativeBridge.value(7, 0);
      if (outcome == 2 && nearby != null && NativeBridge.value(69, 0) != 0) {
        if (!nearby.closed && !defeatedObserver169()) {
          // Capture the local defeat before the native observer transition hides its score row.
          recordPlayerStatistics195(2);
          NativeBridge.command(51, 0, 0, 0, 0);
          closeChat(); modal=""; cancelGesture();
          nearby.finish(); // Empty input turns; preserve any send-error dialog.
        }
        outcome=0;
      }
      if (outcome != 0 && lastOutcome == 0) {
        if (defeatedObserver169()||nearby!=null&&nearby.observing204()) outcome=4;
        lastOutcome = outcome;
        recordPlayerStatistics195(outcome);
        recordCampaignCompletion(outcome);
        if(nearby!=null)nearby.finish();
        modal = "outcome";
        NativeBridge.sound(null, 63, false);
        musicPhase = "outcome";
        String outcomeSound=MatchOutcome.sound(outcome);if(!outcomeSound.isEmpty())sfx(outcomeSound);
        cancelGesture();
      }
      advanceMusic();
    }
  }

  private String liveNamesWire105="";
  private Charset liveNamesCharset106;
  private String[] liveNames105=new String[12];
  private String[] authoredPlayerNames105() {
    String wire=NativeBridge.text(17);
    Charset charset=campaign==null?GameLanguage.charset():campaign.textCharset;
    if(!wire.equals(liveNamesWire105)||!charset.equals(liveNamesCharset106)) {
      liveNamesWire105=wire;liveNamesCharset106=charset;
      liveNames105=EudPlayerNames105.parse(wire,charset);
    }
    return liveNames105;
  }

  private String scenarioPlayerName(int player) {
    String[] live=authoredPlayerNames105();if(player>=0&&player<live.length&&live[player]!=null)return live[player];
    if(scrMatch200!=null&&player>=0&&player<scrGameNames202.length&&scrGameNames202[player]!=null&&!scrGameNames202[player].isEmpty())return scrGameNames202[player];
    if(replayGame){String name=replayNames.get(player);return name!=null&&!name.isEmpty()?name:"Player "+(player+1);}
    if(nearby!=null&&player<nearby.names.length&&nearby.occupants[player]>=0
        &&nearby.names[player]!=null&&!nearby.names[player].isEmpty())return nearby.names[player];
    int local=currentMission!=null?currentMission.optInt("player",0):customSetup.firstHumanSlot();
    return nearby==null&&player==local?selectedProfile:"Player "+(player+1);
  }

  private String scenarioLabel(String value,int width) {
    value=value.replace('\n',' ').replace('\r',' ');
    if(hud.small.measure(value)<=width)return value;
    int low=0,high=value.length();
    while(low<high){int middle=(low+high+1)/2;if(hud.small.measure(value.substring(0,middle)+"...")<=width)low=middle;else high=middle-1;}
    if(low>0&&Character.isHighSurrogate(value.charAt(low-1)))low--;
    return value.substring(0,low)+"...";
  }

  private void drawScenarioLeaderboard(Canvas c) {
    String wire=NativeBridge.text(15);
    if(!wire.equals(leaderboardWire)){leaderboardWire=wire;leaderboard=UmsLeaderboard.parse(wire);}
    if(leaderboard==null)return;
    if(leaderboardHud!=hud) {
      leaderboardHud=hud;
      leaderboardLayout=null;
      byte[] layout=art.read("rez/statlb.bin");
      if(layout!=null)try{leaderboardLayout=new NativeArt.Dialog(layout);}catch(IllegalArgumentException ignored){}
      NativeArt.PCX colors=art.pcx("game/tminimap.pcx",false,-1);
      for(int i=0;i<leaderboardColors.length;i++)leaderboardColors[i]=hud.palette[colors.pixels[i]&255];
    }
    if(leaderboard.countsDown()){
      drawScenarioGoal(c);
      return;
    }
    String title=campaign.text(leaderboard.stringId);if(title.isEmpty())title=PortText.text(leaderboard.fallbackTitle());
    int width=208,rowHeight=Math.max(14,hud.small.height+2),heading=rowHeight+5;
    if(leaderboard.goal>0)heading+=rowHeight;
    int height=heading+leaderboard.entries.size()*rowHeight+8;
    float top=Math.max(34,6+24*resourcePercent/100f);
    if(controls.controlGroups)top=Math.max(top,10+(controlGroupRows()*32-2)*controlGroupScale());
    if(NativeBridge.value(32,0)!=0)top+=hud.large.height+4;
    float bottom=Math.min(NativeHud.WORLD_BOTTOM-8,480-126*commandPercent/100f-8);
    float scale=Math.min(descriptionPercent/100f,(bottom-top)/Math.max(1,height));
    if(scale<=0)return;
    float right=logicalWidth-8-(controls.selectionButton==2?44*touchPercent/100f+8:0);
    float left=Math.max(8,right-width*scale);
    c.save();c.clipRect(left,top,right,Math.min(bottom,top+height*scale));c.translate(left,top);c.scale(scale,scale);
    paint.setStyle(Paint.Style.FILL);paint.setColor(0xc0101820);c.drawRect(0,0,width,height,paint);
    hud.small.draw(c,scenarioLabel(title,width-12),6,4,width-12,0,2,0);
    if(leaderboard.goal>0)hud.small.draw(c,PortText.text("Goal")+": "+leaderboard.goal,6,4+rowHeight,width-12,0,2,0);
    for(int i=0;i<leaderboard.entries.size();i++) {
      UmsLeaderboard.Entry entry=leaderboard.entries.get(i);float y=heading+i*rowHeight;
      paint.setColor(leaderboardColors[entry.color]);c.drawRect(6,y+3,12,y+9,paint);
      hud.small.draw(c,scenarioLabel(scenarioPlayerName(entry.player),width-92),17,y,width-92,0,2,0);
      hud.small.draw(c,Long.toString(entry.value),width-72,y,66,2,2,0);
    }
    c.restore();
  }

  // Goal boards use the map's label beside the first remaining count.
  private void drawScenarioGoal(Canvas c) {
    if(leaderboard.entries.isEmpty())return;
    String label=campaign.text(leaderboard.stringId);
    if(label.isEmpty() && !(leaderboard.retail && leaderboard.type==40))label=hud.string(0x325+leaderboard.type,PortText.text(leaderboard.fallbackTitle()));
    NativeArt.Widget labelControl=leaderboardLayout==null?null:leaderboardLayout.get(0xffe4);
    float scale=descriptionPercent / 100f;
    float originY=0;
    if(controls.controlGroups && !spectating159() && controlGroupRows()>0)
      originY=(controlGroupRows()*32-2)*controlGroupScale()+6;
    float height=leaderboard.entries.size()*14*scale;
    if(showGraphicsSwitch && graphicsChangesAllowed133() && !preparedHd2Directory.isEmpty() &&
        NativeBridge.value(41,0)==0){
      float switchY=controls.controlGroups && !replayGame?Math.max(48,10+(controlGroupRows()*32-2)*controlGroupScale()):48;
      if(originY<switchY+32 && originY+height>switchY)originY=switchY+36;
    }
    c.save();
    c.translate(0,originY);
    c.scale(scale,scale);
    for(int i=0;i<leaderboard.entries.size();i++){
      UmsLeaderboard.Entry entry=leaderboard.entries.get(i);
      NativeArt.Widget box=leaderboardLayout==null?null:leaderboardLayout.get(0xfff6-i);
      NativeArt.Widget value=leaderboardLayout==null?null:leaderboardLayout.get(0xffec-i);
      float x=box==null?2:box.x,y=box==null?2+i*14:box.y;
      paint.setStyle(Paint.Style.FILL);paint.setColor(leaderboardColors[entry.color]);
      c.drawRect(x,y,x+(box==null?10:box.w),y+(box==null?10:box.h),paint);
      int valueX=value==null?16:value.x,valueY=value==null?i*14:value.y,valueWidth=value==null?60:value.w;
      String number=Long.toString(leaderboard.displayValue(entry));
      hud.small.draw(c,number,valueX,valueY,valueWidth,0,7,0);
      if(i==0){
        int labelX=valueX+Math.min(hud.small.measure(number),valueWidth-1)+4;
        int right=labelControl==null?200:labelControl.x+labelControl.w;
        int width=Math.max(1,Math.min(right,(int)(logicalWidth/scale))-labelX);
        hud.small.draw(c,scenarioLabel(label,width),labelX,labelControl==null?0:labelControl.y,width,0,7,0);
      }
    }
    c.restore();
  }

  private void drawGameMessage113(Canvas c, String message) {
    drawMessage203(c,message,null);
  }

  private void drawMessage203(Canvas c,String message,java.util.function.IntFunction<NativeArt.Font> faceAt) {
    float inset = controls.selectionButton == 0 ? 16 : 20 + 44 * touchPercent / 100f;
    float left = controls.selectionButton == 1 ? inset : 16;
    float right = logicalWidth - (controls.selectionButton == 2 ? inset : 16);
    float top = Math.max(38, 10 + 24 * resourcePercent / 100f);
    if (controls.controlGroups) top = Math.max(top, 18 + (controlGroupRows() * 32 - 2) * controlGroupScale());
    float bottom = hud.messageBottom125(left, right, logicalWidth);
    GameMessageLayout113 layout = GameMessageLayout113.fit203(hud.small, message,
        left, top, right, bottom, descriptionPercent / 100f,faceAt!=null);
    c.save(); c.clipRect(left, top, right, bottom);
    c.translate(layout.left, layout.top); c.scale(layout.scale, layout.scale);
    hud.small.drawStyled203(c,message,0,0,layout.width,0,2,layout.lineHeight,faceAt);
    c.restore();
  }

  private void addGameChat203(int slot,String prefix,String name,String body){
    if(clock>=scrChatUntil202)scrGameChat202.clear();
    scrGameChat202.add(GameChat203.Line.player(slot,prefix,name,body));
    if(scrGameChat202.size()>5)scrGameChat202.remove(0);
    scrChatUntil202=clock+8000;
  }
  private void drawPlayerMessages203(Canvas c,String base){
    List<GameChat203.Line> recent=clock<scrChatUntil202?scrGameChat202:Collections.emptyList();
    String[] rows=campaign==null?null:campaign.runtimeRows203;
    String senders=campaign==null?"":campaign.runtimeSenders203;
    GameChat203 transcript=new GameChat203(base,rows,senders,recent);
    if(transcript.text.isEmpty())return;
    if(chatBaseFont203!=hud.small){
      chatBaseFont203=hud.small;
      Arrays.fill(playerNameFaces203,null);
      Arrays.fill(playerNameColors203,0);
    }
    for(int slot=0;slot<8;slot++)if(transcript.needsColor(slot)){
      int color=NativeBridge.value(74,slot);
      if(color!=playerNameColors203[slot]){
        playerNameColors203[slot]=color;
        playerNameFaces203[slot]=color==0?null:hud.small.withColor(color);
      }
    }
    drawMessage203(c,transcript.text,offset->{
      int slot=transcript.slotAt(offset);
      return slot<0?null:playerNameFaces203[slot];
    });
  }
  private void drawCommandFeedback(Canvas c) {
    if (!modal.isEmpty()) return;
    NativeHud.Hit hover = commandHover.tooltip(hud.hits, android.os.SystemClock.uptimeMillis());
    int targeting = NativeBridge.value(0, 0);
    String status = !commandError.isEmpty() && clock < commandErrorUntil ? commandError
        : scrClient200!=null && hud.paused ? PortText.text("Game paused")
        : campaign!=null&&!campaign.runtimeStatus96.isEmpty()?campaign.runtimeStatus96
        : targeting == 1 || targeting == 4 ? "Select target" : "";
    float tooltipBottom = Float.POSITIVE_INFINITY;
    if (!status.isEmpty()) {
      hud.commandError(c, status, logicalWidth);
      // Keep both messages visible: the status keeps its normal position and
      // inspection moves above it instead of replacing or covering it.
      tooltipBottom = hud.commandErrorTop(status, logicalWidth) - 8;
    }
    if (hover != null) {
      hud.tooltip(c, hud.hint(hover), logicalWidth,
          hover.fields == null ? hud.race : NativeHud.number(hover.fields, 15, hud.race), tooltipBottom);
    } else if (!hint.isEmpty() && clock < hintUntil) {
      hud.tooltip(c, hint, logicalWidth, hintSupplyRace < 0 ? hud.race : hintSupplyRace, tooltipBottom);
    }
  }

  private float frontendWidth131 = 640;

  private RectF frontendBounds131() {
    float left = FrontendViewport131.left(frontendWidth131);
    return new RectF(left, 0, 640 - left, 480);
  }

  private void dimBackground134(Canvas c, int color) {
    paint.setColor(color);
    if (page.equals("game")) c.drawRect(0, 0, logicalWidth, 480, paint);
    else c.drawRect(frontendBounds131(), paint);
  }

  private void renderCanvas(Canvas c, double dt) {
    int maxW = c.getMaximumBitmapWidth(), maxH = c.getMaximumBitmapHeight();
    if (maxW != maxBitmapWidth || maxH != maxBitmapHeight) {
      maxBitmapWidth = maxW;
      maxBitmapHeight = maxH;
      if (activeGame && world != null) {
        Bitmap previous = world;
        allocateWorldBitmap();
        if (world != previous) {
          // A new surface can have different texture limits. Keep this already
          // rendered frame until the next tick, without running the UI twice.
          new Canvas(world).drawBitmap(previous, null,
              new Rect(0, 0, world.getWidth(), world.getHeight()), NativeArt.PIXELS);
        }
      }
    }
    if (gpuWorldVisible132()) c.drawColor(Color.TRANSPARENT, PorterDuff.Mode.CLEAR);
    else c.drawColor(Color.BLACK);
    float scale = Math.min(c.getWidth() / (float)logicalWidth, c.getHeight() / 480f);
    int save = c.save();
    c.translate((c.getWidth()-logicalWidth*scale)/2, (c.getHeight()-480*scale)/2);
    c.scale(scale,scale);
    frontendWidth131 = FrontendViewport131.width(c.getWidth(), c.getHeight(),
        RemasteredArt.enabled() && !page.equals("game"));
    if(RemasteredArt.enabled()&&page.equals("story"))
      frontendWidth131=FrontendViewport131.storyWidth(c.getWidth()/scale);
    if (page.equals("game")) {float margin=sideControlsActive192()?sideMargin192():0;c.clipRect(-margin,0,logicalWidth+margin,480);}
    else c.clipRect(frontendBounds131());
    buttons.clear();
    menuCaptions.clear();
    menuBehindModal=!modal.isEmpty();
    try {draw(c,dt);flushMenuButtons();syncSelectionOcclusion113(false);drawGamepadCursor(c);if(desktopMouseActive&&desktopInside)drawPointer(c,desktopX,desktopY,desktopPrimary.equals("world")||gamepadWorld(desktopX,desktopY));} finally {c.restoreToCount(save);}
    drawFpsOverlay161(c);
  }

  private void draw(Canvas c, double dt) {
    presentReplayAcknowledgement();
    menuBehindModal=!modal.isEmpty();
    placementButtonRow = null;
    if (page.equals("results") && results != null) {
      results.canSave = NativeBridge.value(15, 0) != 0;
      results.hot = hoverButton;
      results.draw(c, !modal.isEmpty() ? 0 : dt, frontendWidth131);
      if (modal.startsWith("gamepad")||modal.equals("control-desktop")) {buttons.clear();menuBehindModal=false; drawGamepadSettings(c); return;}
      if(modal.startsWith("replay-")){buttons.clear();menuBehindModal=false;drawReplayDialog(c);return;}
      if (!results.ready() || pendingScreen != null) return;
      NativeArt.Widget save = results.layout.get(61);
      if (save != null)
        addMenuButton(
            save.hit(),
            this::saveCurrentReplay,
            results.canSave,results.buttonCaption(61));
      for (int i = 0; i < 4; i++) {
        final int tab = i;
        NativeArt.Widget w = results.layout.get(i + 3);
        if (w != null)
          addMenuButton(
              w.hit(),
              () -> selectResultsTab(tab),
              true,results.buttonCaption(i+3));
      }
      NativeArt.Widget ok = results.layout.get(7);
      if (ok != null) addMenuButton(ok.hit(), () -> navigate(this::nextMission), true,results.buttonCaption(7));
      return;
    }
    if (page.equals("game")) {
      c.save();
      c.clipRect(0, 0, logicalWidth, NativeHud.WORLD_BOTTOM);
      if (!gpuWorldVisible132())
        RemasteredArt.draw(c, world, null, new RectF(0, 0, logicalWidth, 480), NativeArt.PIXELS);
      c.restore();
      hud.scenarioText = campaign == null ? null : campaign.strings;
      hud.transmissionType =
          campaign != null && campaign.talking >= 0 ? campaign.portraits[campaign.talking] : -1;
      hud.transmissionTalk = NativeBridge.playing(62)||campaign!=null&&campaign.portraitSpeaking;
      hud.paused = scrClient200==null && gameModalPauses151() || !replayGame && NativeBridge.value(54,0)!=0;
      hud.readOnly159 = spectating159();
      hud.showReadOnlyCommands159 = replayGame&&replayMapControls105;
      hud.diplomacyVisible151 = multiplayerGame && !replayGame && !localObserver159() && !defeatedObserver169() && lastOutcome == 0;
      hud.pressedCommand = commandHover.pressed != null ? commandHover.pressed.rect
          : desktopHudHit != null ? desktopHudHit.rect : null;
      hud.pressedButton = pressed == null ? null : pressed.rect;
      float scale = physicalScale();
      float sideMargin = (physicalWidth - logicalWidth * scale) / 2;
      hud.resourceRightInset = Math.max(0, resourceInsetPx - sideMargin) / scale;
      hud.resourceScale = resourcePercent / 100f;
      hud.commandScale = commandPercent / 100f;
      hud.descriptionScale = descriptionPercent / 100f;
      hud.largeGroupIcons = wide && largeGroupIcons;
      hud.gridHotkeys = desktopSettings.gridHotkeys;
      c.save();c.clipRect(0,0,logicalWidth,480);
      hud.draw(c, world, logicalWidth, zoom, clock);
      c.restore();
      if (modal.isEmpty()) {if(replayGame){drawReplayControls(c);flushMenuButtons();}else if(localObserver159()){drawObserverControls159(c);flushMenuButtons();}else if(!defeatedObserver169()){drawSelectionButton(c);drawCommandModeButton(c);drawControlGroups(c);drawEudKeysButton95(c);}drawGraphicsSwitch(c);}
      add(hud.menuRect141(logicalWidth), this::openMenu, true);
      if (campaign == null) {
        String messages=NativeBridge.text(12);
        if(clock<scrChatUntil202&&!scrGameChat202.isEmpty())drawPlayerMessages203(c,messages);
        else if(!messages.isEmpty())drawGameMessage113(c,messages);
      }
      if (campaign != null) {
        if(!campaign.runtimeHint96.isEmpty()){
          float left=Math.max(8,logicalWidth-220),right=logicalWidth-12;
          GameMessageLayout113 hintLayout=GameMessageLayout113.fit(hud.small,campaign.runtimeHint96,
              left,24,right,108,descriptionPercent/100f);
          c.save();c.clipRect(left,24,right,108);c.translate(hintLayout.left,hintLayout.top);c.scale(hintLayout.scale,hintLayout.scale);
          hud.small.draw(c,campaign.runtimeHint96,0,0,hintLayout.width,0,2,hintLayout.lineHeight);c.restore();
        }
        boolean userChat=(nearby!=null||scrClient200!=null) && (clock<scrChatUntil202&&!scrGameChat202.isEmpty()
            || !campaign.message.isEmpty()&&campaign.runtimeSenders203!=null&&!campaign.runtimeSenders203.isEmpty()
            && !campaign.runtimeSenders203.equals("00000000000"));
        if(userChat)drawPlayerMessages203(c,campaign.message);
        else if (!campaign.message.isEmpty()) drawGameMessage113(c, campaign.message);
        String timer = NativeBridge.text(7);
        if (!timer.equals("0:00"))
          hud.large.draw(c, timer, (logicalWidth - 128) / 2f,
              campaignTimerTop192(), 128, 1, 2, 0);
        drawScenarioLeaderboard(c);
      }
      if ((placement || interruptedPlacement136) && NativeBridge.value(0, 0) != 2) {
        placement = false;
        interruptedPlacement136 = false;
      }
      drawCommandFeedback(c);
      drawGameChat96(c);
    } else if (page.equals("movie")) {
      c.save(); c.translate(FrontendViewport131.left(frontendWidth131), 0);
      cinematic.drawCinematic(c, frontendWidth131, 480, clock - cinematicStart, NativeArt.PIXELS);
      cinematicSubtitles150.draw(c,cinematic.cinematicPicture150(),cinematic.cinematicPosition150());
      c.restore();
      add(frontendBounds131(), this::finishCinematic, true);
    } else if (page.equals("title")) {
      RemasteredArt.drawTitle(c, titleArtwork, frontendWidth131, 480, NativeArt.PIXELS);
      if (glue != null) glue.large.draw(c, "Tap to continue", 80, 440, 480, 1, 2, 0);
      add(frontendBounds131(), this::showMain, true);
    } else if (page.equals("story")) {
      drawStory(c);
    } else {
      if (glue != null) {
        glue.draw(c, dt, frontendWidth131);
        if (!glue.connectionPanelDiagnostics155.isEmpty())
          lastConnectionPanel155 = glue.connectionPanelDiagnostics155;
      }
      else {
        paint.setColor(0xff081329);
        c.drawRect(0, 0, 640, 480, paint);
        boolean localMenu=page.equals("nearby") && (nearbyStage.equals("join") || nearbyStage.equals("connection") || nearbyStage.equals("resume-host"));
        if(!localMenu && !(page.equals("custom") && multiplayerSetup)) {
          fallback(c, "StarDroid", 220, 22, 28, 0xffc5cce3);
          fallback(c, "Menu artwork could not load. Use App Options to re-import.", 30, 70, 14, 0xffe1cf47);
        }
      }
      if (page.equals("main")) {
        glueButton(c, 3, null, () -> modal = "choose");
        glueButton(c, 5, "\u0004A\u0001pp Options", () -> activity.runOnUiThread(activity::requestAppOptions));
        glueButton(c, 2, null, () -> activity.runOnUiThread(activity::requestExit));
        glueButton(c, 9, null, () -> activity.runOnUiThread(activity::requestDiagnostics));
        glueButton(c, 4, null, this::openMultiplayer114);
        glueButton(c, 8, null, this::playIntroduction);
      }
      if (page.equals("registry")) drawRegistry(c);
      if (page.equals("custom")) drawCustom(c);
      if (page.equals("replays")) drawReplayBrowser(c);
      if (page.equals("nearby")) drawNearby(c);
      if (page.equals("campaign")) {
        glueButton(c, 6, null, () -> openCampaign153(2));
        glueButton(c, 7, null, () -> openCampaign153(1));
        glueButton(c, 8, null, () -> openCampaign153(0));
        drawCampaignWarning152(c);
        glueButton(c, 9, null, () -> navigate(this::showRegistry));
        glueButton(c, 5, null, () -> openSaves(false));
        glueButton(c, 11, null, () -> navigate(this::showReplays));
        glueButton(c, 10, null, () -> navigate(()->{multiplayerSetup=false;multiplayerSaves=false;showCustom();}));

      }
      if (page.equals("briefing")) { drawBriefing(c); drawTutorialSkip(c); }
      if (glue == null && (page.equals("main") || page.equals("campaign"))) {
        button(c, "App Options", 220, 438, 200, 30,
            () -> activity.runOnUiThread(activity::requestAppOptions), true);
      }
    }
    if(page.equals("game") && nearby!=null && !nearby.status.equals("Connected") && lastOutcome==0)
      hud.small.draw(c,nearby.status,logicalWidth/2f-180,52,360,1,2,0);
    if(page.equals("game") && nearby!=null && networkStats && lastOutcome==0) {
      float networkY=controls.controlGroups?Math.max(70,6+(controlGroupRows()*32-2)*controlGroupScale()):70;
      paint.setColor(0xb0000000);c.drawRect(12,networkY,logicalWidth-12,networkY+36,paint);
      hud.small.draw(c,nearby.summary(),20,networkY+3,logicalWidth-40,0,2,0);
      hud.small.draw(c,String.format(Locale.ROOT,"Display %.0f FPS | Draw %.1f ms/frame",displayFps,drawMs),20,networkY+19,logicalWidth-40,0,2,0);
    }
    if(page.equals("game")&&nearby!=null&&lastOutcome==0&&modal.isEmpty()&&nearby.canDropWaiting105()) {
      float dropY=Math.max(networkStats?114:76,6+(controls.controlGroups?(controlGroupRows()*32-2)*controlGroupScale():0)+(networkStats?44:8));
      button(c,"Drop waiting players",logicalWidth/2f-100,dropY,200,28,()->nearby.dropWaiting105(),true);
    }
    if (page.equals("game") && placement && modal.isEmpty()) drawPlacementButtons(c);
    if (!modal.isEmpty()) {
      flushMenuButtons();
      buttons.clear();
      menuBehindModal=false;
      drawModal(c);
    }
  }

  private void fallback(Canvas c, String s, float x, float y, int size, int color) {
    paint.setColor(color);
    paint.setTextSize(size);
    paint.setTypeface(Typeface.SANS_SERIF);
    for (String l : NativeArt.clean(PortText.text(s)).split("\n")) {
      c.drawText(l, x, y + size, paint);
      y += size + 5;
    }
  }

  private void fallbackMenu(Canvas c,String label,float x,float y,int width,int height,int color){
    paint.setTextSize(16);paint.setTypeface(Typeface.SANS_SERIF);
    String shown=java.text.Normalizer.normalize(PortText.text(label),java.text.Normalizer.Form.NFC),plain=NativeArt.clean(shown).replace('\n',' ');
    float measured=paint.measureText(plain),scale=Math.min(1,width/Math.max(1,measured));
    int normal=color==3?0xffe1cf47:color==5?0xff73798b:0xffc5cce3;
    c.save();c.clipRect(x,y,x+width,y+height);c.translate(x+(width-measured*scale)/2,y+(height-18)/2f);c.scale(scale,1);
    float left=0;int tint=normal;
    for(int i=0;i<shown.length();){
      int ch=shown.codePointAt(i);i+=Character.charCount(ch);if(ch<32){if(ch==4)tint=color==3?0xfff0f4ff:0xffffec73;else if(ch==1)tint=normal;continue;}
      String glyph=new String(Character.toChars(ch));paint.setColor(tint);c.drawText(glyph,left,16,paint);left+=paint.measureText(glyph);
    }
    c.restore();
  }

  private NativeArt.Font font() {
    return page.equals("game") && hud != null ? hud.menuLarge : glue != null ? glue.large : null;
  }

  private void text(Canvas c, String s, float x, float y, int width, int align, int color) {
    NativeArt.Font f = font();
    if (f != null) f.draw(c, s, x, y, width, align, color, 0);
    else fallback(c, s, x, y, 16, color == 3 ? 0xffe1cf47 : 0xffc5cce3);
  }

  private void panel(Canvas c, float x, float y, float w, float h) {
    if (!page.equals("game") && glue != null) {
      RemasteredArt.draw(c, glue.panel(Math.round(w), Math.round(h), false), x, y, NativeArt.PIXELS);
      return;
    }
    if (page.equals("game") && hud != null) {
      RemasteredArt.draw(c, hud.panel(Math.round(w), Math.round(h), false, true), x, y, NativeArt.PIXELS);
      return;
    }
    paint.setColor(0xf309173b);
    c.drawRect(x, y, x + w, y + h, paint);
    paint.setStyle(Paint.Style.STROKE);
    paint.setStrokeWidth(1);
    paint.setColor(0xff4059ad);
    c.drawRect(x + .5f, y + .5f, x + w - .5f, y + h - .5f, paint);
    paint.setColor(0xff172b6f);
    c.drawRect(x + 3.5f, y + 3.5f, x + w - 3.5f, y + h - 3.5f, paint);
    paint.setStyle(Paint.Style.FILL);
  }

  private void button(
      Canvas c,
      String label,
      float x,
      float y,
      float w,
      float h,
      Runnable action,
      boolean enabled) {
    button(c,label,x,y,w,h,action,enabled,true);
  }

  private void button(Canvas c,String label,float x,float y,float w,float h,
      Runnable action,boolean enabled,boolean navigation) {
    if (page.equals("game") && hud != null)
      RemasteredArt.draw(c, hud.panel(Math.round(w), Math.round(h), true, enabled), x, y, NativeArt.PIXELS);
    else if (glue != null) RemasteredArt.draw(c, glue.panel(Math.round(w), Math.round(h), true), x, y, NativeArt.PIXELS);
    else panel(c, x, y, w, h);
    NativeArt.Font f = font();
    queueMenuButton(new RectF(x,y,x+w,y+h),action,enabled,label,navigation,
        shown->{if(f!=null)uiLine(c,shown,f,x+3,y,(int)w-6,(int)h,1,enabled?3:5);
          else fallbackMenu(c,shown,x+3,y,(int)w-6,(int)h,enabled?3:5);});
  }

  private void add(RectF rect, Runnable run, boolean enabled) {
    buttons.add(new Button(rect, run, enabled));
  }

  private void addMenuButton(RectF rect, Runnable run, boolean enabled, String shown) {
    Button button=new Button(rect,run,enabled&&run!=null);
    button.key=button.enabled?MenuLabels.mnemonic(shown):0;
    button.page=page;button.modal=modal;
    buttons.add(button);
  }

  private void queueMenuButton(RectF rect,Runnable run,boolean enabled,String label,
      java.util.function.Consumer<String> drawCaption) {
    queueMenuButton(rect,run,enabled,label,true,drawCaption);
  }

  private void queueMenuButton(RectF rect,Runnable run,boolean enabled,String label,
      boolean navigation,java.util.function.Consumer<String> drawCaption) {
    queueMenuButtonVisual(rect,run,enabled,enabled,label,navigation,drawCaption);
  }

  private void queueMenuButtonVisual(RectF rect,Runnable run,boolean enabled,boolean highlight,String label,
      java.util.function.Consumer<String> drawCaption) {
    queueMenuButtonVisual(rect,run,enabled,highlight,label,true,drawCaption);
  }

  private void queueMenuButtonVisual(RectF rect,Runnable run,boolean enabled,boolean highlight,String label,
      boolean navigation,java.util.function.Consumer<String> drawCaption) {
    if(run==null){drawCaption.accept(NativeArt.clean(PortText.text(label)));return;}
    if(page.equals("game")&&modal.isEmpty()&&!replayGame){
      drawCaption.accept(NativeArt.clean(PortText.text(label)));
      add(rect,run,enabled);return;
    }
    Button button=new Button(rect,run,enabled);button.page=page;button.modal=modal;
    buttons.add(button);
    String id=Math.round(rect.left)+":"+Math.round(rect.top)+":"+Math.round(rect.width())+":"+Math.round(rect.height());
    menuCaptions.add(new MenuCaption(button,new MenuHotkeys.Entry(id,label),highlight,navigation,drawCaption));
  }

  private void flushMenuButtons() {
    if(menuCaptions.isEmpty())return;
    ArrayList<MenuHotkeys.Entry> entries=new ArrayList<>();
    // Only navigation participates in mnemonic allocation. In-place settings and
    // actions keep normal text and must not reserve or respond to letter keys.
    for(MenuCaption caption:menuCaptions)if(caption.navigation&&buttons.contains(caption.button))entries.add(caption.entry);
    (menuBehindModal?backgroundMenuHotkeys:menuHotkeys).assign(page+"|"+(menuBehindModal?"":modal),entries);
    for(MenuCaption caption:menuCaptions)if(buttons.contains(caption.button)){
      caption.button.key=caption.navigation&&caption.button.enabled?caption.entry.key:0;
      String shown=caption.navigation?caption.entry.shown:MenuHotkeys.decorate(caption.entry.label,0);
      caption.draw.accept(caption.highlight?shown:NativeArt.clean(shown));
    }
    menuCaptions.clear();
  }

  private void glueButton(Canvas c, int id, String label, Runnable run) {
    glueButton(c,id,label,run,true);
  }

  private void glueButton(Canvas c, int id, String label, Runnable run, boolean navigation) {
    if (glue == null) {
      int n = buttons.size();
      button(c, label == null ? MenuLabels.forButton(page, id) : label,
          205, 120 + n * 42, 230, 32, run, true,navigation);
      return;
    }
    NativeArt.Widget w = glue.layout.get(id);
    if (w == null || !glue.labelVisible(id)) return;
    boolean enabled=run!=null&&pendingScreen==null&&(glue.transitionDone()||!glue.slide);
    RectF r = w.hit();
    r.offset(glue.shift(w), glue.shiftY(w));
    queueMenuButtonVisual(r,run,enabled,run!=null,MenuLabels.forWidget(glue.name,id,w,label),navigation,
        shown->glue.labelCaption(c,id,shown,run!=null));
  }

  private void message(String text) {
    hint = text;
    modal = "message";
  }

  private final CampaignTitles192 campaignTitles192=new CampaignTitles192();
  private final java.util.Map<String,String> missionTitles192=new java.util.HashMap<>();

  private String localizedMissionTitle192(JSONObject mission) {
    String fallback=mission.optString("title"),id=mission.optString("id");
    boolean film=mission.has("cinematic");
    if(!film&&!CampaignCatalog.supported(id))return fallback;
    int row=film?CampaignTitles192.filmRow(mission.optString("cinematic")):CampaignTitles192.historyRow(mission.optInt("code"));
    final String opening=id.equals("expbonus")?"rez/estz09bx.txt":mission.optString("opening");
    for(File file:GameLocales149.campaignTitleFiles(opening)) {
      String locale=CampaignTitles192.fileLocale(file,GameLocales149.generation(),GameLocales149.textCode());
      String caption="";
      if (file.getName().equals("gluhist.json")) caption=campaignTitles192.historyTitle(file,row);
      else if (file.getName().equals("gluhist.tbl")) {
        try {
          if(file.length()<=1<<20) caption=CampaignTitles192.tableTitle(java.nio.file.Files.readAllBytes(file.toPath()), row, locale);
        } catch(IOException ignored) {}
      } else caption=campaignTitles192.title(file,opening,locale,"",()->{
        try(InputStream in=new FileInputStream(file)){return NativeData.read(in,262144);}
      });
      if(!caption.isEmpty()) {
        if (!caption.equalsIgnoreCase(fallback)) return caption;
        if ("en".equals(locale)) return fallback;
      }
    }
    // Classic localizations commonly ship titles in the core history table;
    // the separately imported campaign CD can still contain English title cards.
    for (int slot : GameLocales149.captionCoreSlots()) {
      String caption=campaignTitles192.coreTitle(slot,row,GameLocales149.textCode(),()->NativeBridge.asset(slot,"rez/gluhist.tbl"));
      if(!caption.isEmpty())return caption.equalsIgnoreCase(fallback)?fallback:caption;
    }
    if (film || opening.isEmpty()) return fallback;
    boolean broodwar=CampaignCatalog.expansion(mission.optInt("code"));
    File source=GameLocales149.campaignSource(gameFiles,broodwar?"StarDroid-Story-BroodWar.zip":StoryData.NAME);
    String locale=CampaignTitles192.fileLocale(source,GameLocales149.generation(),GameLocales149.campaignBaseCode192());
    // Story slots are already open. No scenario load, temporary native archive,
    // or writes to the player's progress are needed to read these small captions.
    return campaignTitles192.title(source,opening,locale,fallback,()->NativeBridge.asset(broodwar?8:7,opening));
  }

  // Keep the normal unlocked list and campaign progression intact. A partial
  // install can contain only later missions, or no maps for this episode.
  private String emptyMissionReason254 = "";

  private void missionList(int race) {
    boolean installedLocked = false;
    listRace = race;
    listScroll = 0;
    missionOffset = 0;
    listVelocity = 0;
    visibleMissions.clear();missionTitles192.clear();
    for (int i = 0; i < missions.length(); i++) {
      JSONObject m = missions.optJSONObject(i);
      if (m != null && m.optString("game").equals(expansion ? "broodwar" : "starcraft")
          && m.optInt("campaignRace", m.optInt("race")) == race
          && !m.optBoolean("hidden")) {
        if(missionAvailable152(m))visibleMissions.add(m);
        else if(installed(m))installedLocked=true;
        CinematicCatalog.Entry film = CinematicCatalog.after(m.optInt("code"));
        if (film != null) {
          JSONObject row=CinematicCatalog.row(film);
          if(missionAvailable152(row))visibleMissions.add(row);
        }
      }
    }
    emptyMissionReason254 = visibleMissions.isEmpty() ? PortText.text(installedLocked
        ? "Complete the previous mission to unlock this mission."
        : "No mission maps are installed. Import your campaign files first.") : "";
    for(JSONObject visible:visibleMissions)
      missionTitles192.put(visible.optString("cinematic",visible.optString("id")),localizedMissionTitle192(visible));
    chosenMission = -1;
    for(int i=0;i<visibleMissions.size();i++)if(missionAvailable152(visibleMissions.get(i))) {chosenMission=i;break;}
    modal = "missions";
  }

  private boolean registryForMultiplayer;
  private float menuHoverX=-1,menuHoverY=-1;

  private void openMultiplayer114() {
    registryForMultiplayer=true;
    modal="multiplayer-choose";
  }

  private void acceptPlayerId114() {
    if(!profiles.contains(selectedProfile))return;
    navigate(registryForMultiplayer?this::showNearby:this::showCampaign);
  }

  private void showRegistry() {
    profileOffset = Math.min(profileOffset, Math.max(0, profiles.size() - 9) * 23);
    listVelocity = 0;
    screen("registry", "glulogin", "palnl", true);
    music("title");
  }

  private void saveProfiles() {
    campaignProgress.synchronize(profiles);
    android.content.SharedPreferences.Editor edit=prefs.edit().putString("profiles",new JSONArray(profiles).toString())
        .putString("profile",selectedProfile).putString(CampaignProgress.KEY,campaignProgress.serialize());
    try {
      PlayerStatistics195 next=playerStatistics195==null?null:PlayerStatistics195.read(playerStatistics195.serialize());
      if(next!=null){next.retain(PlayerStatistics195.owners(campaignProgress,profiles));edit.putString(PlayerStatistics195.KEY,next.serialize());}
      if(!edit.commit())throw new IOException("Could not save Player IDs");
      playerStatistics195=next;
    }catch(Exception failure){android.util.Log.e("StarDroid","Could not save Player IDs and statistics",failure);}
  }

  private void beginPlayerStatistics195(String owner,int mode) {
    statisticsSession195=null;
    if(playerStatistics195==null||campaignProgress.playerName(owner).isEmpty())return;
    try {
      PlayerStatistics195 next=PlayerStatistics195.read(playerStatistics195.serialize());
      next.retain(PlayerStatistics195.owners(campaignProgress,profiles));
      PlayerStatistics195.Session session=next.begin(owner,mode);
      // Commit the issued number before putting it in a save; never reuse a number after restart.
      if(!prefs.edit().putString(PlayerStatistics195.KEY,next.serialize()).commit())throw new IOException("Could not save statistics session");
      playerStatistics195=next;statisticsSession195=session;
    }catch(Exception failure){android.util.Log.e("StarDroid","Could not start player statistics",failure);}
  }

  private void recordPlayerStatistics195(int outcome) {
    if(playerStatistics195==null||statisticsSession195==null||replayGame||localObserver159()||defeatedObserver169()
        ||campaignProgress.playerName(statisticsSession195.owner).isEmpty())return;
    try {
      PlayerStatistics195 next=PlayerStatistics195.read(playerStatistics195.serialize());
      if(!next.finish(statisticsSession195,outcome,NativeBridge.text(9)))return;
      if(!prefs.edit().putString(PlayerStatistics195.KEY,next.serialize()).commit())throw new IOException("Could not save player statistics");
      playerStatistics195=next;
    }catch(Exception failure){android.util.Log.e("StarDroid","Could not record player statistics",failure);}
  }

  private void restorePlayerStatistics195(JSONObject info) {
    statisticsSession195=null;
    if(playerStatistics195==null||replayGame||NativeBridge.value(64,0)!=0||NativeBridge.value(70,0)!=0)return;
    JSONObject saved=info.optJSONObject(PlayerStatistics195.SAVE_KEY);if(saved==null)return;
    String owner=saved.optString("owner","");
    if(campaignProgress.playerName(owner).isEmpty()||(missionCode>0&&!owner.equals(campaignProfile)))return;
    PlayerStatistics195.Session session=playerStatistics195.resume(info,owner);
    if(session!=null&&session.mode==(missionCode>0?PlayerStatistics195.CAMPAIGN:PlayerStatistics195.CUSTOM))statisticsSession195=session;
  }

  private void saveCampaignProgress() {
    prefs.edit().putString(CampaignProgress.KEY, campaignProgress.serialize()).apply();
  }

  private void recordCampaignStarted156() {
    if(!activeGame||!page.equals("game")||missionCode<=0||currentMission==null||currentMission.has("cinematic"))return;
    if(campaignProgress.recordStarted(campaignProfile,currentMission.optString("id"),
        campaign!=null,replayGame,multiplayerGame))saveCampaignProgress();
  }

  private void recordCampaignCompletion(int outcome) {
    String id=currentMission==null||currentMission.has("cinematic")?"":currentMission.optString("id");
    boolean changed=campaignProgress.record(campaignProfile,id,outcome,campaign!=null,replayGame,multiplayerGame);
    if(outcome==1&&campaign!=null&&!replayGame&&!multiplayerGame&&!id.isEmpty()) {
      JSONObject next=nextCampaignMission152();
      if(next!=null)changed|=campaignProgress.unlockScenario(campaignProfile,next.optString("id"));
    }
    if(changed)saveCampaignProgress();
  }

  private boolean missionCompleted(JSONObject mission) {
    return !mission.has("cinematic")&&campaignProgress.completedStage(selectedProfile,mission.optString("id"));
  }

  private JSONObject missionById152(String id) {
    for(int i=0;i<missions.length();i++) {
      JSONObject m=missions.optJSONObject(i);
      if(m!=null&&m.optString("id").equals(id))return m;
    }
    return null;
  }

  private boolean missionAvailable152(JSONObject mission) {
    if(!installed(mission))return false;
    if(mission.has("cinematic")) {
      if(campaignProgress.unlockAll(selectedProfile))return true;
      for(CinematicCatalog.Entry film:CinematicCatalog.ALL)
        if(film.file.equals(mission.optString("cinematic")))
          return campaignProgress.completed(selectedProfile,CampaignCatalog.id(film.after));
      return false;
    }
    return campaignProgress.missionUnlocked(selectedProfile,mission.optString("id"));
  }

  private CampaignPresentation153.Advice campaignAdvisory153;

  private void openCampaign153(int race) {
    if(!page.equals("campaign")||!modal.isEmpty()||pendingScreen!=null||race<0||race>2)return;
    campaignAdvisory153=CampaignPresentation153.advice(campaignProgress,selectedProfile,expansion,race);
    if(campaignAdvisory153==null){missionList(race);return;}
    cancelGesture();
    modal="campaign-advisory153";
  }

  private void answerCampaign153(boolean proceed) {
    if(!modal.equals("campaign-advisory153"))return;
    CampaignPresentation153.Advice advice=campaignAdvisory153;
    campaignAdvisory153=null;
    modal="";
    if(proceed&&advice!=null)missionList(advice.race);
  }

  private void drawCampaignWarning152(Canvas c) {
    if(glue==null||!modal.isEmpty()||pendingScreen!=null||!glue.labelVisible(hoverButton))return;
    int race=hoverButton==6?2:hoverButton==7?1:hoverButton==8?0:-1;if(race<0)return;
    CampaignPresentation153.Advice advice=CampaignPresentation153.advice(campaignProgress,selectedProfile,expansion,race);
    NativeArt.Widget w=glue.layout.get(hoverButton);
    if(advice==null||w==null)return;
    int labelWidth=Math.max(1,(w.rw>0?w.rw:w.w)-w.tx);
    float center=glue.labelX(w,labelWidth)+labelWidth/2f+glue.shift(w);
    float y=CampaignPresentation153.warningTop(glue.labelTop153(w,MenuLabels.forWidget(glue.name,hoverButton,w,null)));
    String warning=PortText.text(advice.warning);
    NativeArt.Font font=glue.large;
    int width=204,lineHeight=font.height+5;
    // The warning belongs to the portrait, like the original campaign menu.
    // It has no tooltip backing and does not move with the mouse or touch point.
    c.save();c.clipRect(center-width/2f,y,center+width/2f,y+lineHeight*3);
    font.draw(c,warning,center-width/2f,y,width,1,2,lineHeight);c.restore();
  }

  private void campaignParagraph153(Canvas c,String text,float x,float y,int width,int height) {
    String shown=PortText.text(text);
    if(glue==null){body(c,shown,x,y,width,height);return;}
    NativeArt.Font font=glue.large;
    if(font.lines(shown,width).size()*(font.height+5)>height)font=glue.dialogue;
    if(font.lines(shown,width).size()*(font.height+5)>height)font=glue.small;
    c.save();c.clipRect(x,y,x+width,y+height);
    font.draw(c,shown,x,y,width,0,2,font.height+5);c.restore();
  }

  private boolean drawCampaignAdvisory153(Canvas c) {
    if(!modal.equals("campaign-advisory153"))return false;
    if(campaignAdvisory153==null){modal="";return true;}
    int width=520,height=252;float x=(logicalWidth-width)/2f,y=110;
    paint.setColor(0xa8000000);c.drawRect(x+4,y+4,x+width-4,y+height-4,paint);
    // Use the same red outline as the other frontend dialogs. The reusable
    // glue panel artwork carries a blue frame in some graphics packs.
    redBorder(c,x,y,width,height,false);
    redBorder(c,x+4,y+4,width-8,height-8,false);
    campaignParagraph153(c,campaignAdvisory153.recommendation,x+20,y+20,width-40,84);
    campaignParagraph153(c,campaignAdvisory153.question,x+20,y+116,width-40,64);
    campaignChoiceButton156(c,"OK",x+20,y+198,232,34,()->answerCampaign153(true));
    campaignChoiceButton156(c,"Cancel",x+268,y+198,232,34,()->answerCampaign153(false));
    return true;
  }

  private void closeMapError161() {
    if(!modal.equals("map-error"))return;
    modal="";buttons.clear();cancelGesture();
  }

  private boolean drawMapError161(Canvas c) {
    if(!modal.equals("map-error")||activeGame)return false;
    int width=520,height=252;float x=(logicalWidth-width)/2f,y=110;
    paint.setColor(0xa8000000);c.drawRect(x+4,y+4,x+width-4,y+height-4,paint);
    redBorder(c,x,y,width,height,false);
    redBorder(c,x+4,y+4,width-8,height-8,false);
    campaignParagraph153(c,hint,x+20,y+20,width-40,160);
    campaignChoiceButton156(c,"OK",x+144,y+198,232,34,this::closeMapError161);
    return true;
  }

  private void campaignChoiceButton156(Canvas c,String label,float x,float y,int width,int height,Runnable action) {
    if(glue!=null){redButton(c,label,x,y,width,height,action,true);return;}
    redBorder(c,x,y,width,height,false);
    queueMenuButton(new RectF(x,y,x+width,y+height),action,true,label,false,
        shown->fallbackMenu(c,shown,x+3,y,width-6,height,3));
  }

  private void drawMissionCheck(Canvas c,float x,float y) {
    // A plain bitmap-style tick matches the menu fonts without introducing
    // an antialiased circle or changing completion's per-mission-ID state.
    Paint pixel=new Paint();pixel.setColor(0xff7cdb58);
    int left=Math.round(x),top=Math.round(y);
    for(int column=-5;column<=4;column++) {
      int row=column<-2?column+4:-column;
      c.drawRect(left+column,top+row,left+column+1,top+row+3,pixel);
    }
  }

  private void newProfile() {
    profileDraft="";profileState198=new EditorState198("",0,0,-1,-1,-1,-1);modal="profile-new";profileEditing=true;
    activity.runOnUiThread(()->{profileInput.clear();profileHistory198=new EditorState198.History();showTextKeyboard(profileInput);});
  }
  private void deleteProfile() {
    if(selectedProfile.isEmpty())return;
    profileDelete=selectedProfile;modal="profile-delete";
  }
  private void cancelProfileDialog(){profileEditing=false;closeChat();modal="";}
  private void confirmProfileDialog(){
    if(modal.equals("profile-new")) {
      String name=NativeArt.clean(profileDraft).replace('\n',' ').trim();if(name.isEmpty())return;
      String existing=null;for(String value:profiles)if(value.equalsIgnoreCase(name))existing=value;
      if(existing==null){if(profiles.size()>=32)return;profiles.add(name);}
      selectedProfile=existing==null?name:existing;
    }else if(modal.equals("profile-delete")) {
      profiles.remove(profileDelete);selectedProfile=profiles.isEmpty()?"":profiles.get(0);
      profileOffset=Math.min(profileOffset,Math.max(0,profiles.size()-9)*23);
    }else return;
    saveProfiles();cancelProfileDialog();
  }
  private void drawProfileDialog(Canvas c){
    dimBackground134(c, 0x60000000);
    float x=(logicalWidth-380)/2f,y=140;
    paint.setColor(0xdb080b10);c.drawRoundRect(new RectF(x,y,x+380,y+192),6,6,paint);redBorder(c,x,y,380,192,false);
    boolean create=modal.equals("profile-new");
    if (glue == null) {
      text(c, create ? "New Player ID" : "Delete Player ID", x+18, y+16, 344, 1, 2);
      body(c, create ? profileDraft + (profileEditing ? "|" : "") : "Delete " + profileDelete + "?",
          x+24, y+65, 332, 54);
      if (create) add(new RectF(x+24,y+65,x+356,y+119),
          () -> {profileEditing=true;activity.runOnUiThread(()->showTextKeyboard(profileInput));}, true);
      button(c, create ? "OK" : "Delete", x+24, y+142, 154, 30, this::confirmProfileDialog,
          !create || !profileDraft.trim().isEmpty() && (profiles.size()<32 || profiles.contains(profileDraft.trim())));
      button(c, "Cancel", x+202, y+142, 154, 30, this::cancelProfileDialog, true);
      return;
    }
    uiLine(c,create?"New Player ID":"Delete Player ID",glue.large,x+18,y+16,344,30,1,2);
    if(create){
      redBorder(c,x+24,y+65,332,32,profileEditing);
      editorField198.draw(c,glue.dialogue,profileState198,x+32,y+65,316,32,3);
      add(new RectF(x+24,y+65,x+356,y+97),()->{profileEditing=true;activity.runOnUiThread(()->showTextKeyboard(profileInput));},true);
      uiLine(c,profiles.size()>=32?"32 IDs saved. Delete one to add another.":"Enter a name (up to 24 characters).",glue.small,x+24,y+102,332,22,0,2);
    }else body(c,"Delete "+profileDelete+"?",x+24,y+65,332,54);
    redNavigationButton(c,create?"OK":"Delete",x+24,y+142,154,30,this::confirmProfileDialog,!create||!profileDraft.trim().isEmpty()&&(profiles.size()<32||profiles.contains(profileDraft.trim())));
    redNavigationButton(c,"Cancel",x+202,y+142,154,30,this::cancelProfileDialog,true);
  }

  private void drawRegistry(Canvas c) {
    if (glue == null) {
      fallbackMenu(c,"Registry",120,82,400,24,3);
      int first = Math.min(profileScroll, Math.max(0, profiles.size()-6));
      for (int i=first; i<Math.min(profiles.size(), first+6); i++) {
        final String name = profiles.get(i);
        float rowY=112+(i-first)*34;panel(c,120,rowY,400,28);
        fallbackMenu(c,NativeArt.clean((name.equals(selectedProfile)?"> ":"")+name),123,rowY,394,28,3);
        add(new RectF(120,rowY,520,rowY+28),()->{selectedProfile=name;saveProfiles();},true);
      }
      button(c, "Up", 120, 320, 94, 28, () -> profileScroll=Math.max(0,first-6), first>0,false);
      button(c, "Down", 226, 320, 94, 28, () -> profileScroll=first+6, first+6<profiles.size(),false);
      button(c, "New ID", 120, 360, 190, 32, this::newProfile, profiles.size()<32);
      button(c, "Delete ID", 330, 360, 190, 32, this::deleteProfile, profiles.contains(selectedProfile));
      button(c, "OK", 120, 402, 190, 32, () -> {
        acceptPlayerId114();
      }, profiles.contains(selectedProfile));
      button(c, "Back", 330, 402, 190, 32, () -> navigate(this::showMain), true);
      return;
    }
    glue.label(c, 9, null, true);
    NativeArt.Widget box = glue.layout.get(8);
    float offset = glue.shift(box);
    profileViewport.set(box.x + offset, box.y, box.x + offset + box.w, box.y + box.h);
    profileOffset = Math.min(profileOffset, Math.max(0, profiles.size() - 9) * 23);
    profileScroll = (int)(profileOffset / 23);
    c.save(); c.clipRect(box.x + offset, box.y, box.x + offset + box.w, box.y + box.h);
    for (int i = profileScroll; i < Math.min(profiles.size(), profileScroll + 10); i++) {
      final String name = profiles.get(i);
      float y = box.y + i * 23 - profileOffset;
      glue.large.draw(c, name, box.x + offset + 4, y + 2, box.w - 8, 0,
          name.equals(selectedProfile) ? 4 : 2, 0);
      RectF row = new RectF(box.x + offset, y, box.x + offset + box.w, y + 23);
      if (row.intersect(profileViewport)) add(row,
          () -> {selectedProfile = name; saveProfiles();}, pendingScreen == null && glue.transitionDone());
    }
    c.restore();
    glueButton(c, 4, null, this::acceptPlayerId114);
    glueButton(c, 5, null, () -> navigate(this::showMain));
    glueButton(c, 6, null, this::newProfile);
    glueButton(c, 7, null, this::deleteProfile);
  }

  private float missionMaxOffset() {return Math.max(0, visibleMissions.size() * 19 - 162);}
  private String historyLabel(JSONObject m) {
    return (m.has("cinematic") ? PortText.text("Cinematic")+": " : m.optInt("code") == 50 ? PortText.text("Tutorial")+": " : m.optInt("number") == 0 ? "" : m.optInt("number") + ". ")
        + missionTitles192.getOrDefault(m.optString("cinematic",m.optString("id")),m.optString("title"));
  }

  private boolean drawHistory(Canvas c) {
    if (glue == null) return false;
    try {
      NativeArt.PCX background = art.pcx("glue/campaign/phist.pcx", true, 138);
      float x = 130, y = 114;
      RemasteredArt.draw(c, background.image, x, y, NativeArt.PIXELS);
      NativeArt.Dialog history = dialog("gluhist");
      NativeArt.Widget heading = history.get(65535), box = history.get(6);
      // Reserve a wider independent rail so labels never sit under its targets.
      missionViewport.set(x + box.x, y + box.y, x + box.x + box.w - 36, y + box.y + box.h);
      missionOffset = Math.min(missionOffset, missionMaxOffset());
      listScroll = (int)(missionOffset / 19);
      glue.small.draw(c, heading.text, x + heading.x, y + heading.y, heading.w, 1, 2, 0);
      c.save(); c.clipRect(missionViewport);
      if(visibleMissions.isEmpty()) {
        int textWidth = Math.max(1,(int)missionViewport.width()-12);
        int rowHeight = Math.max(16,glue.small.height+2);
        int rows = glue.small.lines(emptyMissionReason254,textWidth).size();
        glue.small.draw(c,emptyMissionReason254,missionViewport.left+6,
            Math.max(missionViewport.top,missionViewport.centerY()-rows*rowHeight/2f),textWidth,1,2,rowHeight);
      }
      for (int i = listScroll; i < Math.min(visibleMissions.size(), listScroll + 9); i++) {
        final int index = i;
        JSONObject m = visibleMissions.get(i);
        String label = historyLabel(m);
        float row = y + box.y + i * 19 - missionOffset;
        if(missionCompleted(m))drawMissionCheck(c,x+box.x+10,row+9.5f);
        uiLine(c,label,glue.large,x+box.x+22,row,(int)missionViewport.width()-26,19,0,
            !missionAvailable152(m) ? 5 : i == chosenMission ? 4 : 3);
        RectF hit = new RectF(missionViewport.left, row, missionViewport.right, row + 19);
        if (hit.intersect(missionViewport)) add(hit, () -> chosenMission = index, installed(m));
      }
      c.restore();
      // Original arrows and circular grip, widened together with their targets.
      if (visibleMissions.size() > 8) {
        drawMissionScrollbar(c,new RectF(missionViewport.right,missionViewport.top,x+box.x+box.w,missionViewport.bottom));
      }
      NativeArt.Widget ok = history.get(1), cancel = history.get(3);
      // phist.pcx contains the old narrow button outlines. Clear that interior
      // strip before drawing the wider controls so neither outline remains.
      paint.setColor(Color.BLACK);c.drawRect(x+12,y+202,x+368,y+246,paint);
      if(chosenMission>=0&&!missionAvailable152(visibleMissions.get(chosenMission)))
        uiLine(c,PortText.text("Complete the previous mission to unlock this mission."),glue.small,x+20,y+202,328,20,1,2);
      button(c, "OK", x + 20, y + ok.y, 164, 34, () -> {
        if (chosenMission >= 0) {JSONObject m = visibleMissions.get(chosenMission); navigate(() -> chooseMission(m));}
      }, chosenMission >= 0 && missionAvailable152(visibleMissions.get(chosenMission)));
      button(c, "Cancel", x + 196, y + cancel.y, 164, 34, () -> modal = "", true);
      return true;
    } catch (Exception e) {return false;}
  }

  private void drawMissionScrollbar(Canvas c,RectF rail) {
    int originalHeight=Math.round(rail.height()/1.75f);
    float scale=rail.height()/originalHeight;
    c.save();c.translate(rail.left+(rail.width()-16*scale)/2,rail.top);c.scale(scale,scale);
    glue.scrollbar(c,0,0,originalHeight,missionMaxOffset()==0?0:missionOffset/missionMaxOffset());c.restore();
    add(new RectF(rail.left,rail.top,rail.right,rail.top+32),
        ()->{missionOffset=Math.max(0,missionOffset-19);listVelocity=0;},missionOffset>0);
    add(new RectF(rail.left,rail.bottom-32,rail.right,rail.bottom),
        ()->{missionOffset=Math.min(missionMaxOffset(),missionOffset+19);listVelocity=0;},missionOffset<missionMaxOffset());
    Button bar=new Button(new RectF(rail.left,rail.top+32,rail.right,rail.bottom-32),()->{},missionMaxOffset()>0);
    bar.vertical=true;
    final float inset=23*scale-32, travel=(originalHeight-46)*scale;
    final long[] dragStarted={Long.MIN_VALUE};final float[] grip={0};
    bar.slider=v->{
      float maximum=missionMaxOffset(),position=v*bar.rect.height()-inset;
      if(dragStarted[0]!=downAt) {
        dragStarted[0]=downAt;float thumb=maximum>0?missionOffset/maximum*travel:0;
        grip[0]=Math.abs(position-thumb)<=9*scale?position-thumb:0;
      }
      missionOffset=Math.max(0,Math.min(maximum,(position-grip[0])/travel*maximum));listVelocity=0;
    };
    buttons.add(bar);
  }

  private void inspectMap(File map) throws Exception {
    if (map.length() > 64 * 1024 * 1024) throw new IOException("Map is too large.");
    NativeBridge.open(3, map.getPath());
    byte[] chk = NativeBridge.asset(3, "staredit/scenario.chk");
    if (chk == null) throw new IOException("No scenario in this map.");
    NativeMapInfo info=NativeMapInfo.parse(chk,GameLanguage.mapCharset());
    Map<String,byte[]> chunks=info.sections;
    int w=info.width,h=info.height;
    customMapInfo=info;customMapScenario107=chk;inspectedMap107=map;
    customMapProfile171=EudMapProfile171.identify(chk);
    customName=NativeArt.clean(info.title);if(customName.isEmpty())customName=NativeMaps.label(map);
    customDescription=NativeArt.clean(info.description);
    mapDetailsOffset=0;mapDetailsText=null;listVelocity=0;
    customWidth=w;customHeight=h;customStarts=info.starts;
    if(mapThumbnail!=null)mapThumbnail.recycle();mapThumbnail=null;mapPreviewError="";
    try {mapThumbnail=mapPreviews.create(chunks,w,h);}catch(Exception e){mapPreviewError="Preview unavailable";}

    customTileset = new String[] {"Badlands", "Space Platform", "Installation", "Ashworld", "Jungle", "Desert", "Ice", "Twilight"}[info.tileset];
  }

  private void validateCustomSetup(MatchSetup setup,boolean multiplayer)throws Exception {
    if(page.equals("custom")&&!customMaps.contains(customMap))throw new IOException("No maps match this filter.");
    if(customMapInfo==null)throw new IOException("Choose a readable map.");
    if(setup.useMapSettings) {
      setup.checkMapSettings(customMapInfo.owners,customMapInfo.races,customMapInfo.forces);
      if(multiplayer&&setup.humanSlots()<2)throw new IOException("This map has fewer than two human player slots.");
    } else {
      if(!customMapInfo.meleeCompatible)throw new IOException("Choose Use Map Settings for this map.");
      if(multiplayer&&customStarts<2)throw new IOException("Multiplayer needs at least two starting locations.");
      if(setup.starts>customStarts)throw new IOException("The map has fewer starting locations than this setup.");
    }
    MatchSetup.read(setup.json(),multiplayer);
  }

  private byte[] nearbyMapBytes(File source,MatchSetup setup)throws Exception {
    if(!setup.useMapSettings)return NativeBridge.asset(3,"staredit/scenario.chk");
    // A UMS map can contain its own speech/music. Sharing only its CHK loses it.
    try(InputStream in=new FileInputStream(source)){return NativeData.read(in,NearbyProtocol.MAX_MAP);}
  }

  private void cancelScrLookup200(){
    ++scrLookup200;
    if(scrScan200!=null){scrScan200.interrupt();scrScan200=null;}
    scrSelected200=null;scrMap200=null;
  }

  private void selectRoom200(String id){
    selectedNearby=id;
    RemasteredMdns200.Room room=nearbyRadio==null?null:nearbyRadio.remasteredRoom200(id);
    if(room!=null && scrSelected200!=null && room.id.equals(scrSelected200.id) && room.sameAdvertisement(scrSelected200))return;
    cancelScrLookup200();scrSelected200=room;
    if(room==null){scrStatus200="";return;}
    String reason=ScrRoomMap200.rejection(room);
    if(reason!=null){scrStatus200=reason;return;}
    scrStatus200="Checking installed maps…";
    final int check=scrLookup200;
    scrScan200=new Thread(()->{
      File found=null;
      try{
        List<File> local=new ArrayList<>();
        for(File f:NativeMaps.list(gameFiles))if(NativeMaps.owns113(gameFiles,f))local.add(f);
        found=ScrRoomMap200.find(local,room.mapFileSize,room.mapCrc,room.mapMd5);
      }catch(IOException unavailable){}
      final File match=found;
      enqueue(()->{if(check!=scrLookup200)return;scrScan200=null;scrMap200=match;
        scrStatus200=match==null?"Join to download the map from the PC.":"Map matches. Ready to join.";});
    },"StarDroid PC map check");
    scrScan200.start();
  }

  private <T> T scrWorker200(int generation,java.util.concurrent.Callable<T> job) throws Exception {
    java.util.concurrent.FutureTask<T> task=new java.util.concurrent.FutureTask<>(()->{
      if(!running || generation!=nearbyGeneration || scrClient200==null)throw new IOException("PC session closed");
      return job.call();
    });
    if(!running)throw new IOException("Game is closing");
    enqueue(task);
    try{return task.get(15,java.util.concurrent.TimeUnit.SECONDS);}
    catch(java.util.concurrent.ExecutionException failure){
      if(failure.getCause() instanceof Exception)throw (Exception)failure.getCause();
      throw failure;
    }catch(java.util.concurrent.TimeoutException timeout){
      task.cancel(false);
      throw new IOException("The game stopped responding while exchanging PC turns.",timeout);
    }catch(Exception failure){task.cancel(false);throw failure;}
  }

  private void prepareScrGame203(ScrLanClient200 session,int generation,File map,int slot,int hostSlot,int legacyRace,
                                 java.util.concurrent.Callable<int[]> initialize)throws Exception {
    java.util.concurrent.atomic.AtomicBoolean mayEnter=new java.util.concurrent.atomic.AtomicBoolean(true);
    java.util.concurrent.FutureTask<Void> preparation=new java.util.concurrent.FutureTask<>(()->{
      if(!running || generation!=nearbyGeneration || scrClient200!=session || !mayEnter.get())
        throw new IOException("PC session closed");
      NativeHud preparedHud=null;
      boolean started=false;
      try{
        prepareBattlefield204();
        int[] dimensions=initialize.call();
        int race=legacyRace>=0?legacyRace:dimensions!=null && dimensions.length>=3?dimensions[2]:-1;
        if(race<0 || race>2 || dimensions==null || dimensions.length<2 || dimensions[0]<=0 || dimensions[1]<=0)
          throw new IOException("Could not start the PC game on this map.");
        if(!mayEnter.get() || !running || generation!=nearbyGeneration || scrClient200!=session)
          throw new IOException("PC session closed");
        applyInterfaceGraphicsPolicy();
        preparedHud=createHud(race);
        if(!running || scrClient200!=session || generation!=nearbyGeneration || !session.claimPrepared203(mayEnter))
          throw new IOException("PC session closed");
        startScrGame200(map,slot,hostSlot,race,preparedHud);
        started=true;
        return null;
      }finally{
        if(!started){
          if(preparedHud!=null){preparedHud.close();if(hud==preparedHud)hud=null;}
          if(generation==nearbyGeneration && scrClient200==session){
            NativeBridge.endGame();
            activeGame=false;multiplayerGame=false;
          }
        }
      }
    });
    enqueue(preparation);
    try{session.awaitPreparation203(preparation);}
    finally{
      mayEnter.set(false);
      preparation.cancel(false);
    }
  }

  private void startScrGame200(File map,int slot,int hostSlot,int race,NativeHud preparedHud)throws IOException {
    scrSlot200=slot;scrHostSlot201=hostSlot;missionCode=0;missionRace=race;expansion=true;replayGame=false;multiplayerGame=true;multiplayerSaves=false;
    campaign=null;currentMission=null;releaseSavedMap();activeMapSource=map;customName=scrMatch200.map;
    lastOutcome=0;instant=false;commandError="";errorSeq=-1;statisticsSession195=null;
    if(hud!=null)hud.close();hud=preparedHud;
    pendingScreen=null;closeChat();activeGame=true;startMission();
  }

  private File installPcMap201(File staged,String offeredName) throws Exception {
    NativeMaps.Validator validator=NativeMapCatalog113.validator(map->NativeBridge.mapScenario(map.getPath()));
    validator.check(staged);
    String name=offeredName.replace('\\','/');
    name=name.substring(name.lastIndexOf('/')+1).replaceAll("[\\p{Cntrl}]","").trim();
    if(name.length()>150 || !NativeMaps.isMap(name))name="PC map.scx";
    File map=NativeMaps.install(new NativeMaps.Staged(staged,name),gameFiles,true);
    validator.installed(map);
    return map;
  }

  private void previewPcMap202(File map) {
    customMapInfo=null;customMapScenario107=null;inspectedMap107=null;customWidth=customHeight=0;
    if(mapThumbnail!=null){mapThumbnail.recycle();mapThumbnail=null;}
    mapPreviewError=map==null?"Waiting for map":"Preview unavailable";
    if(map!=null)try{inspectMap(map);}catch(Exception ignored){/* The lobby can still show the advertised map name. */}
  }

  private void joinScrRoom200(){
    final RemasteredMdns200.Room room=nearbyRadio==null?null:nearbyRadio.remasteredRoom200(selectedNearby);
    if(room==null || !ScrRoomMap200.supported(room) || scrSelected200==null || !room.id.equals(scrSelected200.id) ||
        !room.sameAdvertisement(scrSelected200) || scrScan200!=null){selectRoom200(selectedNearby);return;}
    final File map=scrMap200;
    if(map!=null && (!NativeMaps.owns113(gameFiles,map) || !map.isFile() || map.length()!=room.mapFileSize)){cancelScrLookup200();selectRoom200(selectedNearby);return;}
    android.net.Network network=nearbyRadio.remasteredNetwork200();
    if(network==null){message(PortText.text("PC connection ended"));return;}
    if(!requireCurrentImports160())return;
    closeNearby();scrMatch200=room;scrStatus200="Connecting to PC";
    previewPcMap202(map);showNearbyLobby();
    final int generation=nearbyGeneration;
    try{
      scrClient200=new ScrLanClient200(room,selectedProfile,map,cache,(staged,name)->{
        File installed=installPcMap201(staged,name);
        enqueue(()->{if(generation==nearbyGeneration && scrClient200!=null && !activeGame)previewPcMap202(installed);});
        return installed;
      },new ScrLanClient200.Listener(){
        public void lobby202(ScrLanPeer200.LobbyView view){
          enqueue(()->{
            if(generation!=nearbyGeneration || scrClient200==null)return;
            int previous=scrLobby202==null?-1:scrLobby202.countdownSeconds;
            scrLobby202=view;
            if(view.countdownSeconds>=0 && view.countdownSeconds!=previous && foreground)sfx("countdown");
          });
        }
        public void chat202(int peer,String name,String text){
          enqueue(()->{if(generation==nearbyGeneration && scrClient200!=null) {
            scrLobbyChat202.add(name+": "+text);
            if(scrLobbyChat202.size()>64)scrLobbyChat202.remove(0);
          }});
        }
        public void gameNames202(String[] names){
          enqueue(()->{if(generation==nearbyGeneration && scrClient200!=null)
            System.arraycopy(names,0,scrGameNames202,0,scrGameNames202.length);});
        }
        public void gameChat202(int slot,String name,String text,boolean whisper){
          enqueue(()->{if(generation==nearbyGeneration && scrClient200!=null && activeGame){
            addGameChat203(slot,whisper?"["+PortText.text("Whisper")+"] ":"",name,text);
          }});
        }
        public void status(String text){enqueue(()->{if(generation==nearbyGeneration && scrClient200!=null)scrStatus200=text;});}
        private ScrLanClient200 session;
        public void preparing203(ScrLanClient200 owner){session=owner;}
        public void prepare(File local,int slot,int[] races,long seed)throws Exception{
          verifyPcMap(local);
          prepareScrGame203(session,generation,local,slot,0,races[slot],
              ()->NativeBridge.scrInit200(local.getAbsolutePath(),slot,races,seed));
        }
        private void verifyPcMap(File local)throws IOException{
          if(!NativeMaps.owns113(gameFiles,local) || ScrRoomMap200.find(Collections.singletonList(local),room.mapFileSize,room.mapCrc,room.mapMd5)==null)
            throw new IOException("The installed map changed. Rejoin the PC room.");
        }
        public void prepare201(File local,int slot,int[] peers,int[] races,int[] controllers,int[] teams,int[] colors,
                               int mode,int speed,int turnRate,long seed)throws Exception{
          verifyPcMap(local);
          prepareScrGame203(session,generation,local,slot,peers[0],-1,
              ()->NativeBridge.scrInit201(local.getAbsolutePath(),slot,peers,races,controllers,teams,colors,mode,speed,turnRate,seed));
        }
        public void turns201(int sequence,byte[][] commands)throws Exception{
          scrWorker200(generation,()->{NativeBridge.scrApplyTurn201(sequence,commands);return null;});
        }
        public void turns202(int sequence,byte[][] commands,int[] slots,int[] reasons)throws Exception{
          scrWorker200(generation,()->{NativeBridge.scrApplyTurn202(sequence,commands,slots,reasons);return null;});
        }
        public byte[] localTurn(int update)throws Exception{
          return scrWorker200(generation,()->NativeBridge.scrLocalTurn200(update,-1));
        }
        public void turns(int sequence,byte[] host,byte[] guest)throws Exception{
          scrWorker200(generation,()->{NativeBridge.scrApplyTurn200(sequence,host,guest);return null;});
        }
        public void ended(String reason){enqueue(()->{if(generation==nearbyGeneration && scrClient200!=null)endScrRoom200(reason);});}
      });
      scrClient200.start(network::bindSocket);
    }catch(Exception failure){endScrRoom200(failure.getMessage());}
  }

  private void endScrRoom200(String reason){
    ScrLanClient200 client=scrClient200;scrClient200=null;
    if(client!=null)client.close();
    lastNetworkDiagnostics="Remastered PC: "+reason;
    if(lastOutcome!=0 || page.equals("results"))return;
    int outcome=activeGame?NativeBridge.value(7,0):0;
    if(outcome!=0){lastOutcome=outcome;cancelGesture();showResults();return;}
    if(activeGame){NativeBridge.endGame();activeGame=false;multiplayerGame=false;if(hud!=null){hud.close();hud=null;}}
    pendingScreen=null;modal="";closeChat();scrStatus200="PC connection ended";showNearbyLobby();
    if(reason!=null && !reason.trim().isEmpty())scrStatus200=PortText.text(scrStatus200)+"\n"+PortText.text(reason);
  }

  private void closeNearby() {
    cancelScrLookup200();
    ScrLanClient200 client=scrClient200;scrClient200=null;
    if(client!=null)client.close();
    scrMatch200=null;scrSlot200=-1;scrHostSlot201=-1;
    Arrays.fill(scrGameNames202,null);scrLobby202=null;scrLobbyChat202.clear();scrGameChat202.clear();scrChatUntil202=0;
    closeChat();movingSlot=-1;
    if(nearby!=null)lastNetworkDiagnostics=nearby.diagnostics()+"\n"+(nearbyRadio==null?"":nearbyRadio.diagnostics());
    if(nearby!=null)nearby.leave();
    if(nearbyRadio!=null)nearbyRadio.close();
    nearbyGeneration++;
    nearby=null;nearbyRadio=null;nearbyGames.clear();observerOnlyRooms204.clear();roomOffset199=0;nearbyTransport="";
  }

  private void showNearby() {
    closeNearby();roomPassword198="";nearbyResume=null;nearbyResuming=false;multiplayerSetup=false;multiplayerSaves=true;
    NativeBridge.endGame();activeGame=false;multiplayerGame=false;campaign=null;currentMission=null;lastOutcome=0;
    nearbySetup=newCustomSetup113(true);installBundledMaps();customMaps=NativeMaps.list(gameFiles);if(customRace<0)customRace=1;
    restoreConnection200();
    nearbyStage="connection";screen("nearby","gluconn","palnl",true);
    nearbyStatus="Choose a connection, then host or join a game.";
  }
  private void showNearbyLobby() {
    if(page.equals("nearby") && nearbyStage.equals("lobby") && glue!=null && !glue.exiting)return;
    nearbyStage="lobby";screen("nearby","gluchat","palnl",true);
  }
  private void hostCustom() {
    multiplayerSetup=true;multiplayerSaves=true;nearbyResume=null;nearbyResuming=false;showCustom();
  }
  private void joinNearby() {
    nearbyStage="join";selectedNearby="";screen("nearby","glujoin","palnl",true);openNearby(false);
  }
  private void createNearby() {
    try {
      requireMapExpansion116(nearbyExpansion);
      validateCustomSetup(nearbySetup,true);
      if(!nearbySetup.useMapSettings) {
        for(int i=1;i<8;i++)nearbySetup.controllers[i]=i<customStarts?1:0;
        nearbySetup.races[0]=customRace<0?new Random().nextInt(3):customRace;
      }
      customRace=nearbySetup.races[nearbySetup.firstHumanSlot()];
      showNearbyLobby();openNearby(true);
    }catch(Exception e){hint=e.getMessage();modal="map-error";}
  }

  private File nearbySourceMap() throws Exception {
    if(customMap!=null)return customMap;
    File map=new File(cache,"weave.scx");cache.mkdirs();
    if(!map.exists())try(InputStream in=activity.getAssets().open("native/weave.scx");FileOutputStream out=new FileOutputStream(map)) {
      out.write(NativeData.read(in,NearbyProtocol.MAX_MAP));
    }
    return map;
  }

  private void openNearby(boolean hosting) {
    if(!requireCurrentImports160())return;
    closeNearby();multiplayerProblem139="";final int generation=nearbyGeneration;
    nearby=new RoomMatch(hosting,customRace,selectedProfile,new RoomMatch.Engine(){
      private byte[][] sessionNames;private int sessionHost=-1;
      private boolean statisticsResumed195;
      private final String statisticsOwner195=campaignProgress.playerId(selectedProfile);
      public JSONObject coreData139(){return NativeSurface.this.multiplayerCoreData139();}
      public void sessionIdentity(byte[][] names,int hostSlot){sessionNames=names;sessionHost=hostSlot;}
      public byte[] snapshot(){return NativeBridge.multiplayerSave();}
      public void restore(byte[] state)throws Exception {statisticsResumed195=true;statisticsSession195=null;NativeBridge.multiplayerRestore(state);nearbySetup.validateRestoredEudOptions109(NativeBridge.value(61,0));}
      public void countdown(int seconds){if(seconds>0)sfx("countdown");}
      public void reloading(){activeGame=false;lastOutcome=0;modal="";movingSlot=-1;showNearbyLobby();}
      public boolean briefing140(){
        closeChat();modal="";activeGame=false;
        if(hud==null)hud=createHud(missionRace);
        music("briefing");showBriefing();return true;
      }
      public void briefingCancelled140(){
        NativeBridge.sound(null,62,false);closeBriefMovies();pendingScreen=null;modal="";
        activeGame=false;showNearbyLobby();music("title");
      }

      public long[] prepare(byte[] chk,MatchSetup settings,int slot,boolean bw) throws Exception {
        statisticsResumed195=false;statisticsSession195=null;
        if(!requireCurrentImports160())throw new IOException("Game data must be reimported before playing.");
        File map=NativeData.nearbyMap(chk,cache);
        // A resumed legacy melee match may legitimately retain its old terrain
        // rules. UMS payloads must never reach Classic simulation with BW units.
        if(settings.useMapSettings)MapExpansion116.require(MapExpansion116.classify(NativeBridge.mapScenario(map.getPath())),bw);
        nearbySetup=settings;
        NativeBridge.endGame();NativeBridge.open(3,"");
        inspectMap(map);
        validateCustomSetup(settings,true);
        multiplayerGame=true;multiplayerSaves=true;missionCode=0;int viewSlot=slot<0?sessionHost:slot;missionRace=settings.races[viewSlot];expansion=bw;campaign=null;currentMission=null;
        releaseSavedMap();activeMapSource=map;
        prepareBattlefield204();
        long[] info=NativeBridge.configuredInit(slot,nearbySetup.races,nearbySetup.controllers,nearbySetup.difficulty,bw,nearbySetup.freeForAll,true,nearbySetup.teams,nearbySetup.teamGame,nearbySetup.heroMode,nearbySetup.useMapSettings,nearbySetup.colors,sessionNames,sessionHost,nearbySetup.nativeEudTiming(),nearbySetup.nativeEudOptions109(),nearbySetup.matchOptions113,false);
        campaign=settings.useMapSettings?new NativeCampaign(NativeBridge.chk(),viewSlot,true):null;
        speed=nearbySetup.frameMs();nearbyExpansion=bw;
        if(!nearbyStage.equals("lobby"))showNearbyLobby();
        activeGame=false;lastOutcome=0;instant=false;commandError="";errorSeq=-1;
        // Lobby edits need simulation validation, not an invisible HUD rebuild.
        // Construct the final race console/portraits once when the match starts.
        if(hud!=null){hud.close();hud=null;}
        applyInterfaceGraphicsPolicy();
        return info;
      }
      public int worldFrame198(){return NativeBridge.value(8,0);}
      public boolean nativeChat203(){return NativeBridge.value(41,0)==1;}
      public void gameChat203(int slot,String prefix,String name,String text){
        if(activeGame)addGameChat203(slot,prefix,name,text);
      }
      public void privateLine198(String text){if(page.equals("game")){hint=text;hintUntil=clock+6000;}}
      public void chat(String text){NativeBridge.eudChat(text.getBytes(java.nio.charset.StandardCharsets.UTF_8));}
      public byte[] collect(){return NativeBridge.multiplayerCollect();}
      public long hash(){return NativeBridge.multiplayerHash();}
      public void apply(byte[][] commands){NativeBridge.multiplayerApplyAll(commands);}
      public void step(){NativeBridge.multiplayerStep();}
      public int frameMs(int index){return NativeBridge.value(44,index);}
      public boolean gamePaused(){return NativeBridge.value(54,0)!=0;}
      public int dropWaitSeconds(){return NativeBridge.value(58,0);}
      public long dropClock105(){return NativeBridge.value(59,0)&0xffffffffL;}
      public void started(){closeChat();pendingScreen=null;if(hud==null)hud=createHud(missionRace);activeGame=true;
        // Shared multiplayer snapshots predate local statistics identity; count fresh matches only.
        if(!statisticsResumed195&&!nearby.observing204())beginPlayerStatistics195(statisticsOwner195,PlayerStatistics195.MULTIPLAYER);
        else statisticsSession195=null;
        startMission();}
      public void stopped(String reason,boolean surrender){
        if(generation!=nearbyGeneration)return;
        if(lastOutcome!=0 || activeGame && NativeBridge.value(7,0)!=0 && NativeBridge.value(69,0)==0)return;
        nearbyStatus=reason;multiplayerProblem139=reason==null?"":reason;
        if(page.equals("briefing")){NativeBridge.sound(null,62,false);closeBriefMovies();pendingScreen=null;}
        if(surrender && activeGame && page.equals("game")) {
          NativeBridge.multiplayerPeerLeft();nearby=null;modal="";hint="Opponent left the match";hintUntil=clock+4000;return;
        }
        modal="nearby-error";cancelGesture();
      }
    },new RoomMatch.Link(){
      public void send(int peer,byte[] bytes){if(generation==nearbyGeneration && nearbyRadio!=null)nearbyRadio.send(peer,bytes);}
      public void drop(int peer){if(generation==nearbyGeneration && nearbyRadio!=null)nearbyRadio.drop(peer);}
      public void close(){if(generation==nearbyGeneration && nearbyRadio!=null)nearbyRadio.close();}
    },new NearbyMapCache(new File(cache,"nearby-maps")),()->System.nanoTime()/1000000);
    final RoomMatch match=nearby;
    try {
      if(hosting) {
        File source=nearbySourceMap();inspectMap(source);
        if(!nearbyResuming)requireMapExpansion116(nearbyExpansion);
        validateCustomSetup(nearbySetup,true);
        match.hostSettings(nearbySetup,nearbyResume);nearbyResume=null;
        match.hostMap(nearbyMapBytes(source,nearbySetup),customName,nearbyExpansion);
      }
      nearbyRadio=new NativeNearby(activity,new NativeNearby.Listener(){
        public void status(String s){enqueue(()->{if(generation==nearbyGeneration){nearbyStatus=s;nearbyTransport=s;if(!match.connected)match.status=s;}});}
        public void found(String id,String name){found(id,name,false);}
        public void found(String id,String name,boolean observerOnly){enqueue(()->{
          if(generation!=nearbyGeneration||nearbyGames.size()>=64&&!nearbyGames.containsKey(id))return;
          nearbyGames.put(id,name);
          if(observerOnly)observerOnlyRooms204.add(id);else observerOnlyRooms204.remove(id);
          if(selectedNearby.equals(id)&&RemasteredMdns200.isRoomId(id))selectRoom200(id);
        });}
        public void lost(String id){enqueue(()->{if(generation==nearbyGeneration){nearbyGames.remove(id);observerOnlyRooms204.remove(id);if(id.equals(selectedNearby)){selectedNearby="";cancelScrLookup200();}}});}
        public void connected(int peer,String name){enqueue(()->{if(generation==nearbyGeneration){if(!hosting&&nearbyRadio!=null)nearbyRadio.stopRemasteredBrowser200();match.connected(peer,name);}});}
        public void received(int peer,byte[] data){enqueue(()->{if(generation==nearbyGeneration)match.receive(peer,data);});}
        public void disconnected(int peer){enqueue(()->{if(generation==nearbyGeneration)match.disconnected(peer);});}
        public void failed(String s){enqueue(()->{if(generation==nearbyGeneration)match.fail(s);});}
      });
      nearbyRadio.roomOptions198(ordinaryLan198,hosting?roomPassword198:"");nearbyRadio.useWifi(nearbyWifi);nearbyRadio.start(hosting,selectedProfile);
    }catch(Exception e){match.fail(e.getMessage());}
  }

  private void joinSelectedRoom199(){joinSelectedRoom204(false);}
  private void joinSelectedRoom204(boolean observe){
    if(!observe&&observerOnlyRooms204.contains(selectedNearby))return;
    if(nearby!=null&&!nearby.requestObserver204(observe))return;
    if(RemasteredMdns200.isRoomId(selectedNearby)){joinScrRoom200();return;}
    if(nearbyRadio!=null&&!selectedNearby.isEmpty()&&!RemasteredMdns200.isRoomId(selectedNearby))nearbyRadio.join(selectedNearby);
  }
  private boolean hostPasswordScreen199(){
    return page.equals("custom")&&multiplayerSetup||page.equals("nearby")&&nearbyStage.equals("resume-host");
  }
  private void roomField198(boolean address){
    final int generation=nearbyGeneration;final String previous=roomPassword198;
    activity.runOnUiThread(()->{
      if(activity.isFinishing()||activity.isDestroyed())return;
      android.widget.EditText input=new android.widget.EditText(activity);
      input.setSingleLine(true);input.setSaveEnabled(false);
      input.setInputType(address?android.text.InputType.TYPE_CLASS_PHONE:android.text.InputType.TYPE_CLASS_TEXT|android.text.InputType.TYPE_TEXT_VARIATION_PASSWORD);
      input.setFilters(new android.text.InputFilter[]{new android.text.InputFilter.LengthFilter(address?15:64)});
      if(!address){input.setText(previous);input.setSelection(input.length());}
      new android.app.AlertDialog.Builder(activity).setTitle(PortText.text(address?"Host IPv4 address":"Set room password")).setView(input)
        .setPositiveButton(PortText.text(address?"Find":"Save"),(dialog,which)->{String value=input.getText().toString();enqueue(()->{
          if(generation!=nearbyGeneration)return;
          if(address){if(nearbyRadio!=null&&nearbyStage.equals("join"))nearbyRadio.query198(value.trim());}
          else if(hostPasswordScreen199())roomPassword198=value;
        });}).setNegativeButton(PortText.text("Cancel"),null).show();
    });
  }
  private void drawHostPassword199(Canvas c,int x,int y,int width){
    boolean locked=!roomPassword198.isEmpty();
    int toggleWidth=(width-5)*7/12;
    roomButton199(c,PortText.text(locked?"Room password: On":"Room password: Off"),x,y,toggleWidth,25,()->{
      if(roomPassword198.isEmpty())roomField198(false);else roomPassword198="";
    },true);
    if(locked)roomButton199(c,PortText.text("Change password"),x+toggleWidth+5,y,width-toggleWidth-5,25,()->roomField198(false),true);
  }
  private void setConnection200(int type) {
    ordinaryLan198=type==NativeNearby.LAN199;
    nearbyWifi=type==NativeNearby.DIRECT199;
  }

  private void restoreConnection200() {
    int type=prefs.getInt("multiplayer-connection",-1);
    if(!NativeNearby.supportsConnection200(activity,type))type=NativeNearby.preferred199(activity);
    setConnection200(type);
  }

  private void connectionRow200(Canvas c,String label,int type,RectF list,int index,int height,NativeArt.Font font) {
    float top=list.top+index*height;
    RectF hit=new RectF(list.left,top,list.right,top+height);
    boolean selected=type==(ordinaryLan198?NativeNearby.LAN199:nearbyWifi?NativeNearby.DIRECT199:NativeNearby.BLUETOOTH199);
    queueMenuButton(hit,()->{
      setConnection200(type);
      prefs.edit().putInt("multiplayer-connection",type).apply();
    },true,label,false,shown->{
      int width=(int)list.width()-2;
      c.save();c.clipRect(hit.left,top,hit.right,Math.min(list.bottom,hit.bottom+1));
      if(font!=null)font.draw(c,MenuHotkeys.fit(font,shown,width),hit.left+2,top,width,0,selected?4:3,0);
      else fallback(c,shown,hit.left+2,top,14,selected?0xffb4fc74:0xff4cc428);
      c.restore();
    });
  }

  private void drawConnection200(Canvas c) {
    NativeArt.Widget control=glue==null?null:glue.layout.get(5);
    boolean usable=control!=null && control.type==12 && control.x>=0 && control.y>=0 && control.w>=48 && control.h>=30 &&
        control.x+control.w<=640 && control.y+control.h<=480;
    RectF list=usable?control.rect():new RectF(53,92,333,226);
    NativeArt.Font font=null;
    if(glue!=null)font=usable?glue.labelFont(control):glue.large;
    int rowHeight=Math.min((int)list.height()/3,(font==null?16:glue.connectionRowHeight202(font))+3);
    if(glue==null || !glue.panels.containsKey(1)){
      int left=Math.max(0,(int)list.left-12),top=Math.max(0,(int)list.top-44);
      roomBacking199(c,left,top,Math.min(640,(int)list.right+4)-left,Math.min(480,(int)list.bottom+4)-top);
    }
    if(glue!=null && glue.layout.get(65535)!=null)glue.label(c,65535,"Select Connection",true);
    else if(glue!=null)uiLine(c,"Select Connection",glue.button,list.left-3,list.top-33,220,20,0,2);
    else fallback(c,"Select Connection",list.left-3,list.top-33,16,0xffa4b4f8);
    connectionRow200(c,"Bluetooth + Wi-Fi Direct",NativeNearby.DIRECT199,list,0,rowHeight,font);
    connectionRow200(c,"Bluetooth",NativeNearby.BLUETOOTH199,list,1,rowHeight,font);
    connectionRow200(c,"Wi-Fi LAN",NativeNearby.LAN199,list,2,rowHeight,font);
    String name=ordinaryLan198?"Wi-Fi LAN":nearbyWifi?"Bluetooth + Wi-Fi Direct":"Bluetooth";
    if(glue==null)roomLine199(c,name,380,90,224,36,4);
    else uiLine(c,name,glue.dialogue,380,90,224,36,1,4);
    body(c,ordinaryLan198?"Find hosts on the same Wi-Fi or Ethernet network.":nearbyWifi?"Find nearby devices over Bluetooth. Each connection switches to Wi-Fi Direct when available.":"Connect nearby devices directly over Bluetooth.",380,140,222,110);
    if(glue==null || glue.layout.get(14)==null)roomLine199(c,"Multiplayer",35,255,220,20,2);
    else customLabel(c,14,"Multiplayer",glue.large,0);
    roomAction199(c,-1,"Host Game",58,284,262,30,()->navigate(this::hostCustom),true);
    roomAction199(c,-1,"Join Game",58,322,262,30,()->navigate(this::joinNearby),true);
    roomAction199(c,9,"Load Saved",441,383,152,22,()->{multiplayerSaves=true;openSaves(false);},true);
    roomAction199(c,10,"Cancel",477,419,132,22,()->navigate(this::showMain),true);
  }

  private void drawResumeHost200(Canvas c){
    if(glue!=null)customLabel(c,65535,PortText.text("Host saved game"),glue.large,0);
    else roomLine199(c,PortText.text("Host saved game"),50,59,220,20,2);
    roomLine199(c,customName.replace('\n',' '),60,95,260,34,2);
    roomLine199(c,"Human slots: "+nearbySetup.humanSlots(),60,144,260,24,2);
    drawHostPassword199(c,60,174,267);
    roomAction199(c,-1,"Host Game",60,284,264,30,()->navigate(()->{showNearbyLobby();openNearby(true);}),true);
    roomAction199(c,10,"Back",477,419,132,22,()->navigate(this::showNearby),true);
  }

  private void resumeHostSetup199(){
    nearbyStage="resume-host";screen("nearby","gluconn","palnl",true);
  }
  private boolean inRoomPicker199() { return page.equals("nearby") && nearbyStage.equals("join"); }

  private void roomLine199(Canvas c,String label,int x,float y,int width,int height,int color) {
    if(glue==null) fallbackMenu(c,label,x,y,width,height,color);
    else uiLine(c,label,glue.dialogue,x,y,width,height,0,color);
  }

  private void roomButton199(Canvas c,String label,int x,int y,int width,int height,Runnable action,boolean enabled) {
    if(glue==null)button(c,label,x,y,width,height,action,enabled,false);
    else redButton(c,label,x,y,width,height,action,enabled);
  }

  private void roomAction199(Canvas c,int id,String label,int x,int y,int w,int h,Runnable action,boolean navigation) {
    NativeArt.Widget control=glue==null?null:glue.layout.get(id);
    if(control!=null && control.type==14 && control.x>=0 && control.y>=0 && control.w>0 && control.h>0 &&
       control.x+control.w<=640 && control.y+control.h<=480) glueButton(c,id,label,action,navigation);
    else if(glue!=null)redButton(c,label,x,y,w,h,action,action!=null,navigation);
    else button(c,label,x,y,w,h,action,action!=null,navigation);
  }

  private void roomBacking199(Canvas c,int left,int top,int width,int height) {
    paint.setColor(0xff10141d);
    c.drawRect(left,top,left+width,top+height,paint);
    redBorder(c,left,top,width,height,false);
  }

  private void drawRoomPicker199(Canvas c) {
    if(!nearbyGames.containsKey(selectedNearby))selectedNearby="";
    roomOffset199=RoomPicker199.clampOffset(roomOffset199,nearbyGames.size());
    if(glue==null || !glue.panels.containsKey(1))roomBacking199(c,40,48,318,309);
    if(glue==null || !glue.panels.containsKey(2))roomBacking199(c,400,48,212,252);
    roomLine199(c,"Join Game",59,57,280,26,2);
    c.save();c.clipRect(RoomPicker199.LEFT,RoomPicker199.TOP,RoomPicker199.RIGHT,RoomPicker199.BOTTOM);
    int index=0;
    for(Map.Entry<String,String> entry:nearbyGames.entrySet()) {
      final String id=entry.getKey();
      float y=RoomPicker199.TOP+index++*RoomPicker199.ROW-roomOffset199;
      if(y+RoomPicker199.ROW<=RoomPicker199.TOP)continue;
      if(y>=RoomPicker199.BOTTOM)break;
      boolean selected=id.equals(selectedNearby);
      if(selected){paint.setColor(0xb4451714);c.drawRect(RoomPicker199.LEFT,y,RoomPicker199.RIGHT,y+RoomPicker199.ROW,paint);}
      redBorder(c,RoomPicker199.LEFT,y,RoomPicker199.RIGHT-RoomPicker199.LEFT,RoomPicker199.ROW-1,selected);
      roomLine199(c,entry.getValue(),RoomPicker199.LEFT+5,y,RoomPicker199.RIGHT-RoomPicker199.LEFT-10,RoomPicker199.ROW,selected?4:3);
      RectF hit=new RectF(RoomPicker199.LEFT,Math.max(y,RoomPicker199.TOP),RoomPicker199.RIGHT,Math.min(y+RoomPicker199.ROW,RoomPicker199.BOTTOM));
      add(hit,()->{if(nearbyGames.containsKey(id))selectRoom200(id);},true);
    }
    if(nearbyGames.isEmpty())roomLine199(c,"No rooms found",RoomPicker199.LEFT+4,RoomPicker199.TOP,276,26,2);
    c.restore();
    if(nearbyGames.size()>8){
      boolean up=roomOffset199>0,down=roomOffset199<RoomPicker199.clampOffset(Float.MAX_VALUE,nearbyGames.size());
      roomButton199(c,"Previous",64,294,130,20,()->{roomOffset199=RoomPicker199.clampOffset(roomOffset199-8*RoomPicker199.ROW,nearbyGames.size());listVelocity=0;},up);
      roomButton199(c,"Next",214,294,130,20,()->{roomOffset199=RoomPicker199.clampOffset(roomOffset199+8*RoomPicker199.ROW,nearbyGames.size());listVelocity=0;},down);
    }
    boolean pc=RemasteredMdns200.isRoomId(selectedNearby);
    body(c,pc?PortText.text(scrStatus200):nearby==null?nearbyStatus:nearby.status,410,85,190,95);
    body(c,selectedNearby.isEmpty()?"Select a host":nearbyGames.get(selectedNearby),410,190,190,pc?56:36);
    if(!pc&&nearby!=null&&nearbyGames.containsKey(selectedNearby))
      roomButton199(c,"Join as observer",410,229,188,25,()->joinSelectedRoom204(true),!nearby.connected);
    if(ordinaryLan198)roomButton199(c,"Find by IP",410,260,188,26,()->roomField198(true),nearbyRadio!=null);
    roomAction199(c,15,"Search Again",58,330,146,24,nearbyRadio==null?null:()->nearbyRadio.refresh(),false);
    roomAction199(c,13,"Join",441,380,152,28,nearbyRadio!=null && !observerOnlyRooms204.contains(selectedNearby) && (!pc || (scrSelected200!=null && scrScan200==null && ScrRoomMap200.supported(scrSelected200))) && nearbyGames.containsKey(selectedNearby)?this::joinSelectedRoom199:null,true);
    roomAction199(c,14,"Cancel",477,416,132,28,()->navigate(this::showNearby),true);
  }

  private void drawNearby(Canvas c) {
    if(nearbyStage.equals("join")) {
      if(pendingScreen==null && (glue==null || !glue.exiting && glue.transitionDone()))drawRoomPicker199(c);
      return;
    }
    if(pendingScreen!=null || glue!=null && (glue.exiting || !glue.transitionDone()))return;
    if(nearbyStage.equals("connection")){drawConnection200(c);return;}
    if(nearbyStage.equals("resume-host")){drawResumeHost200(c);return;}
    if(glue==null){drawMenuUnavailable(c,this::showMain);return;}
    MatchSetup setup=nearby==null?nearbySetup:nearby.setup;
    boolean pc=scrMatch200!=null;
    boolean host=!pc&&(nearby==null||nearby.host);
    boolean editable=nearby!=null&&!nearby.closed&&nearby.countdown==0;
    boolean mapRules=!pc&&setup.useMapSettings;
    boolean teams=pc?scrMatch200.sdkType==13:setup.teamGame;
    boolean canChat=pc?scrClient200!=null&&scrLobby202!=null&&scrLobby202.localSlot>=0:nearby!=null&&!nearby.closed;
    int slots=pc?(scrLobby202==null?0:scrLobby202.seats.length):setup.starts;
    int visible=0;
    for(int i=0;i<slots;i++) {
      ScrLanPeer200.LobbySeat seat=pc?scrLobby202.seats[i]:null;
      if(pc && seat.type==0)continue;
      final int slot=i;float y=34+visible++*26;
      boolean closed=pc?seat.type==8:setup.controllers[i]==0;
      String player;
      if(pc)player=seat.peer>=0?(seat.name.isEmpty()?"Player "+(seat.slot+1):seat.name):closed?"Closed":seat.type==1?"Computer":"Player (Open)";
      else player=closed?"Closed":setup.controllers[i]==2?"Computer":nearby!=null&&nearby.occupants[i]>=0?nearby.names[i]:"Player (Open)";
      if(pc && seat.peer>=0 && !seat.mapReady && seat.downloadPercent>=0)player+=" ("+seat.downloadPercent+"%)";
      uiLine(c,Integer.toString(i+1),glue.dialogue,29,y,21,24,0,2);
      boolean slotEnabled=editable&&host&&(!mapRules||setup.humanSlot(i));
      final int nameW=mapRules?112:teams?118:164;
      redBorder(c,52,y,nameW,24,movingSlot==i);
      queueMenuButton(new RectF(52,y,52+nameW,y+24),()->lobbySlot(slot),slotEnabled,player,false,
          shown->uiLine(c,shown,glue.dialogue,57,y,nameW-10,24,0,slotEnabled?menuColor(52,y,nameW,24,true):2));
      final float raceX=mapRules?172:teams?178:224;final int raceW=mapRules?76:teams?78:90;
      redBorder(c,raceX,y,raceW,24,false);
      boolean raceEnabled=pc?canChat&&seat.local&&scrLobby202.countdownSeconds<0:
          editable&&!nearby.resuming&&!closed&&(host||i==nearby.localSlot)&&setup.raceSelectable(i);
      String race=closed?"":pc?(seat.race>=0&&seat.race<3?MatchSetup.RACES[seat.race]:seat.race==ScrLanPeer200.RANDOM_RACE?"Random":"Select Race"):setup.raceLabel(i);
      queueMenuButton(new RectF(raceX,y,raceX+raceW,y+24),()->{
        if(pc){if(scrClient200!=null)scrClient200.chooseRace201(seat.race>=0&&seat.race<2?seat.race+1:seat.race==2?ScrLanPeer200.RANDOM_RACE:0);}
        else try{nearby.changeRace(slot);}catch(Exception e){nearby.fail(e.getMessage());}
      },raceEnabled,race,false,shown->uiLine(c,shown,glue.dialogue,raceX+5,y,raceW-10,24,0,menuColor(raceX,y,raceW,24,raceEnabled)));
      if(mapRules)drawMapTeam(c,!closed?setup.mapForces[i]:-1,256,y,100,24);
      else {
        if(teams) {
          int team=pc?seat.team:setup.teams[i];
          redButton(c,team>0?"Team "+team:"",264,y,58,24,()->{try{nearby.setup.teams[slot]=nearby.setup.teams[slot]%8+1;nearby.settingsChanged();}catch(Exception e){nearby.fail(e.getMessage());}},editable&&host&&!nearby.resuming&&!closed);
        }
        if(pc){
          if(!closed){
            final int sx=teams?330:322,sw=teams?26:34;
            boolean enabled=canChat&&scrLobby202.canPickColor(slot);
            queueMenuButton(new RectF(sx,y,sx+sw,y+24),()->openLobbyColors(null,slot,sx,y+24,true),enabled,"Player color",false,
                shown->drawColorSwatch(c,seat.color,sx,y,sw,24,enabled,false));
          }
        }
        else lobbyColorButton(c,setup,slot,teams?330:322,y,teams?26:34,24,true,editable&&!nearby.resuming&&!closed&&(host||i==nearby.localSlot));
      }
    }
    if(pc)uiLine(c,scrMatch200.name,glue.dialogue,410,57,190,20,1,2);
    else drawMatchOptionsButton113(c,setup,true,editable);
    uiLine(c,(pc?scrMatch200.map:customName).replace('\n',' '),glue.dialogue,410,80,190,24,1,2);
    drawMapDetailsThumbnail(c,441,108,128,128);
    String dimensions=customWidth>0&&customHeight>0?customWidth+" x "+customHeight+" · ":"";
    uiLine(c,dimensions+(pc||nearbyExpansion?"Brood War":"StarCraft"),glue.tiny,410,238,190,14,1,2);
    String mode=pc?(teams?"Top vs Bottom":scrMatch200.sdkType==2?"Free for All":"Melee"):setup.mode();
    boolean changeSettings=editable&&host&&!nearby.resuming;
    mapSettingButton(c,mode,410,255,190,20,()->changeLobbySetting(0),changeSettings&&!mapRules);
    if(!pc)mapSettingButton(c,mapRules?"Difficulty: Map Settings":"Difficulty: "+setup.difficultyLabel112(),410,279,190,20,()->changeLobbySetting(1),changeSettings&&!mapRules);
    mapSettingButton(c,"Speed: "+MatchSetup.SPEEDS[pc?scrMatch200.speed:setup.speed],410,303,190,20,()->changeLobbySetting(2),changeSettings);
    if(!pc && nearby!=null)mapSettingButton(c,"Network: "+(nearby.turnFrames198()==4?"Standard":nearby.turnFrames198()==8?"Buffered":"High buffer"),410,327,190,20,()->{try{int f=nearby.turnFrames198();nearby.latency198(f==4?8:f==8?12:4);}catch(Exception e){nearby.fail(e.getMessage());}},editable&&host&&!nearby.briefing140);
    if(!pc&&nearby!=null)mapSettingButton(c,nearby.observersAllowed204()?"Observers: On":"Observers: Off",
        410,351,190,20,()->{try{nearby.allowObservers204(!nearby.observersAllowed204());}catch(Exception e){nearby.fail(e.getMessage());}},
        editable&&host&&!nearby.briefing140);
    String instructions=pc?(canChat&&scrLobby202.countdownSeconds<0?"Tap your race or color to change it.":""):
        movingSlot>=0?"Tap a destination slot to move "+nearby.names[movingSlot]+".":mapRules?"Map player slots and teams are preserved. Choose an open human slot.":
        host?(teams?"Tap names to move players; tap a team or color to change it.":"Tap players, open slots, races or colors to change them."):"Tap your race or color to change it.";
    if(!pc&&nearby!=null&&!nearby.observerRoster204().isEmpty())instructions="Observers: "+nearby.observerRoster204();
    body(c,instructions,30,250,328,42);
    int countdown=pc?(scrClient200!=null&&scrLobby202!=null?scrLobby202.countdownSeconds:-1):nearby==null?-1:nearby.countdown;
    body(c,(pc?countdown>=0:countdown>0)?"Starting in "+countdown+"…":pc?PortText.text(scrStatus200):nearby==null?nearbyStatus:nearby.status,30,290,328,34);
    ArrayList<String> lines=new ArrayList<>();
    if(pc||nearby!=null)for(String line:pc?scrLobbyChat202:nearby.chat)lines.addAll(glue.small.lines(line,324));
    c.save();c.clipRect(30,332,358,434);int lineHeight=Math.max(13,glue.small.height+2),shown=100/lineHeight;
    for(int i=Math.max(0,lines.size()-shown),row=0;i<lines.size();i++,row++)glue.small.draw(c,lines.get(i),32,333+row*lineHeight,0,0,2,0);c.restore();
    redBorder(c,30,455,277,18,chatEditing);
    if(chatEditing)editorField198.draw(c,glue.small,chatState198,35,455,267,18,4);
    else uiLine(c,chatDraft.isEmpty()?"Type a message…":chatDraft,glue.small,35,455,267,18,0,2);
    add(new RectF(30,455,307,473),this::openChat,canChat);
    redButton(c,"Send",313,455,45,18,this::sendChat,canChat&&!chatDraft.trim().isEmpty());
    if(host) {
      NativeArt.Widget w=glue.layout.get(7);boolean enabled=nearby!=null&&nearby.ready&&nearby.countdown==0&&!nearby.closed;
      if(w!=null)queueMenuButton(w.hit(),()->nearby.start(),enabled,MenuLabels.forWidget(glue.name,7,w,"Start Game"),caption->glue.labelCaption(c,7,caption,enabled));
    }else if(!pc||scrClient200!=null)customLabel(c,7,"Waiting for host",glue.dialogue,1);
    glueButton(c,8,null,()->navigate(pc?this::joinNearby:this::showNearby));
  }
  private int lobbyColorArgb(int color) {
    if(lobbyColors==null) {
      lobbyColors=new int[LobbyResolution201.COLOR_IDS];
      for(int i=0;i<lobbyColors.length;i++)lobbyColors[i]=0xff000000|LobbyResolution201.getColorRgb(i);
      try {
        NativeArt.PCX swatches=art.pcx("game/tminimap.pcx",false,-1);
        byte[] palette=art.read("tileset/badlands.wpe");
        if(swatches.pixels.length>=MatchSetup.COLOR_COUNT&&palette.length>=1024)
          for(int i=0;i<MatchSetup.COLOR_COUNT;i++){int at=(swatches.pixels[i]&255)*4;lobbyColors[i]=Color.rgb(palette[at]&255,palette[at+1]&255,palette[at+2]&255);}
      } catch(Exception ignored) {}
    }
    return lobbyColors[Math.max(0,Math.min(lobbyColors.length-1,color))];
  }

  private void drawColorSwatch(Canvas c,int color,float x,float y,int width,int height,boolean enabled,boolean selected) {
    boolean hot=enabled&&menuHot(x,y,width,height);
    paint.setColor(selected?0xffe8e7d4:hot?0xffd92b24:0xff777b86);
    c.drawRoundRect(new RectF(x,y,x+width,y+height),4,4,paint);
    if(color==LobbyResolution201.COLOR_NONE){
      paint.setColor(0xff141922);c.drawRoundRect(new RectF(x+2,y+2,x+width-2,y+height-2),3,3,paint);
      uiLine(c,"?",glue.tiny,x,y,width,height,1,enabled?4:2);
      return;
    }
    paint.setColor(lobbyColorArgb(color));
    c.drawRoundRect(new RectF(x+2,y+2,x+width-2,y+height-2),3,3,paint);
    if(!enabled){paint.setColor(0xa0000000);c.drawRoundRect(new RectF(x+2,y+2,x+width-2,y+height-2),3,3,paint);}
  }

  private void lobbyColorButton(Canvas c,MatchSetup setup,int slot,float x,float y,int width,int height,boolean room,boolean enabled) {
    if(setup.useMapSettings)return;
    queueMenuButton(new RectF(x,y,x+width,y+height),()->openLobbyColors(setup,slot,x,y+height,room),enabled,"Player color",false,
        shown->drawColorSwatch(c,setup.colors[slot],x,y,width,height,enabled,false));
  }

  private boolean lobbyColorEditable() {
    if(lobbyColorPc!=null)return lobbyColorPc==scrClient200 && scrLobby202!=null && scrLobby202.canPickColor(lobbyColorSlot);
    MatchSetup current=lobbyColorRoom?(nearby==null?null:nearby.setup):(multiplayerSetup?nearbySetup:customSetup);
    return current==lobbyColorSetup&&current!=null&&!current.useMapSettings&&lobbyColorSlot>=0&&lobbyColorSlot<current.starts&&current.controllers[lobbyColorSlot]!=0
        &&(!lobbyColorRoom||!nearby.closed&&!nearby.playing&&!nearby.resuming&&nearby.countdown==0&&(nearby.host||nearby.localSlot==lobbyColorSlot));
  }

  private void openLobbyColors(MatchSetup setup,int slot,float x,float bottom,boolean room) {
    lobbyColorPc=setup==null && room?scrClient200:null;
    lobbyColorSetup=setup;lobbyColorSlot=slot;lobbyColorRoom=room;
    if(!lobbyColorEditable())return;
    if(chatEditing)closeChat();
    cancelGesture();buttons.clear();menuCaptions.clear();
    lobbyColorX=Math.max(8,Math.min(logicalWidth-pickerWidth()-8,x-64));
    lobbyColorY=bottom+4+pickerHeight()<=472?bottom+4:Math.max(8,bottom-pickerHeight()-24);
    modal="lobby-colors";
  }

  private void closeLobbyColors() {
    cancelGesture();buttons.clear();menuCaptions.clear();modal="";lobbyColorSetup=null;lobbyColorPc=null;lobbyColorSlot=-1;
  }

  private void selectLobbyColor(int color) {
    if(!lobbyColorEditable()){closeLobbyColors();return;}
    if(lobbyColorPc!=null){
      if(scrLobby202.colorAvailable(lobbyColorSlot,color)){
        lobbyColorPc.chooseColor(lobbyColorSlot,color);
        closeLobbyColors();
      }
      return;
    }
    if(!lobbyColorSetup.colorAvailable(lobbyColorSlot,color))return;
    MatchSetup setup=lobbyColorSetup;int slot=lobbyColorSlot;boolean room=lobbyColorRoom;
    closeLobbyColors();
    try{if(room){nearby.changeColor(slot,color);if(nearby.host)rememberMatchChoices161(nearby.setup);}else if(setup.setColor(slot,color))rememberMatchChoices161(setup);}
    catch(Exception e){if(nearby!=null)nearby.fail(e.getMessage());}
  }

  private int pickerWidth(){return lobbyColorPc==null?164:240;}
  private int pickerHeight(){return lobbyColorPc==null?128:154;}

  private boolean drawLobbyColorPicker(Canvas c) {
    if(!modal.equals("lobby-colors"))return false;
    if(glue==null||!lobbyColorEditable()){closeLobbyColors();return true;}
    final float x=lobbyColorX,y=lobbyColorY;final int width=pickerWidth(),height=pickerHeight();
    dimBackground134(c, 0x38000000);
    paint.setColor(0xed080b10);c.drawRoundRect(new RectF(x,y,x+width,y+height),5,5,paint);redBorder(c,x,y,width,height,false);
    uiLine(c,"Player color",glue.small,x+8,y+5,width-16,18,1,2);
    boolean pc=lobbyColorPc!=null;
    int count=pc?LobbyResolution201.COLOR_NONE+1:MatchSetup.COLOR_COUNT;
    int columns=pc?6:4;
    for(int i=0;i<count;i++) {
      final int color=i;float sx=x+10+(i%columns)*38,sy=y+29+(i/columns)*30;
      boolean enabled=pc?scrLobby202.colorAvailable(lobbyColorSlot,i):lobbyColorSetup.colorAvailable(lobbyColorSlot,i);
      boolean selected=(pc?scrLobby202.seats[lobbyColorSlot].color:lobbyColorSetup.colors[lobbyColorSlot])==i;
      queueMenuButton(new RectF(sx,sy,sx+30,sy+24),()->selectLobbyColor(color),enabled,"Player color",false,
          shown->drawColorSwatch(c,color,sx,sy,30,24,enabled,selected));
    }
    // Four disjoint outside regions dismiss without activating the lobby below.
    add(new RectF(0,0,logicalWidth,y),this::closeLobbyColors,true);
    add(new RectF(0,y+height,logicalWidth,480),this::closeLobbyColors,true);
    add(new RectF(0,y,x,y+height),this::closeLobbyColors,true);
    add(new RectF(x+width,y,logicalWidth,y+height),this::closeLobbyColors,true);
    return true;
  }

  private void lobbySlot(int slot) {
    if(nearby==null||!nearby.host)return;
    try{
      if(movingSlot>=0){int from=movingSlot;movingSlot=-1;nearby.move(from,slot);rememberMatchChoices161(nearby.setup);}
      else if(nearby.occupants[slot]>=0)movingSlot=slot;
      else if(!nearby.resuming)nearby.setSlot(slot,nearby.setup.useMapSettings?1-nearby.setup.controllers[slot]:(nearby.setup.controllers[slot]+1)%3);
    }catch(Exception e){nearby.fail(e.getMessage());}
  }
  private void changeLobbySetting(int field){
    if(nearby==null||!nearby.host||nearby.resuming)return;
    try{if(nearby.setup.useMapSettings&&field!=2)return;if(field==0){if(nearby.setup.teamGame){nearby.setup.teamGame=false;nearby.setup.freeForAll=false;}else nearby.setup.cycleMode();}else if(field==3)nearby.setup.heroMode=!nearby.setup.heroMode;else if(field==1){nearby.changeDifficulty112((nearby.setup.difficulty+1)%MatchSetup.DIFFICULTIES112.length);rememberMatchChoices161(nearby.setup);return;}else nearby.setup.speed=(nearby.setup.speed+1)%7;nearby.settingsChanged();if(field==2)rememberMatchChoices161(nearby.setup);}
    catch(Exception e){nearby.fail(e.getMessage());}
  }
  private void changeLobbyEudTiming(){
    if(nearby==null||!nearby.host||nearby.resuming||nearby.playing||nearby.countdown>0||nearby.closed||!nearby.setup.useMapSettings)return;
    try{nearby.changeEudTiming(nearby.setup.eudTiming99==2?1:2);rememberEudTiming(nearby.setup);}
    catch(Exception e){nearby.fail(e.getMessage());}
  }
  private int preferredEudTiming(File map){
    int fallback=EudMapProfile171.timing(preferredEudProfile171(map));
    int value=prefs.getInt("custom-eud-timing99:"+(map==null?"":map.getName()),fallback);
    return value>=1&&value<=2?value:fallback;
  }
  private int preferredEudProfile171(File map) {
    return map!=null&&map.equals(inspectedMap107)?customMapProfile171:EudMapProfile171.DEFAULT;
  }
  private void rememberEudTiming(MatchSetup setup){
    if(setup.useMapSettings&&setup.eudTiming99>=1&&setup.eudTiming99<=2)
      prefs.edit().putInt("custom-eud-timing99:"+(customMap==null?"":customMap.getName()),setup.eudTiming99).apply();
  }
  private void cycleCustomEudTiming(){
    MatchSetup setup=multiplayerSetup?nearbySetup:customSetup;
    if(!setup.useMapSettings)return;
    setup.eudTiming99=setup.eudTiming99==2?1:2;rememberEudTiming(setup);
  }

  private MatchSetup eudOptionsSetup107() {
    return eudOptionsRoom107?(nearby==null?null:nearby.setup):(multiplayerSetup?nearbySetup:customSetup);
  }

  private boolean showEudOptionsButton107(MatchSetup setup) {
    return setup!=null&&setup.useMapSettings&&customMapInfo!=null&&customMapInfo.showEudOptions107();
  }

  private boolean mapTextLanguageAvailable107() {
    return customMapInfo!=null&&!customMapInfo.usesEud&&(page.equals("custom")||page.equals("nearby")&&nearbyStage.equals("lobby")
        &&nearby!=null&&!nearby.closed&&!nearby.playing&&nearby.countdown==0);
  }

  private boolean eudOptionsAvailable107() {
    MatchSetup current=eudOptionsSetup107();
    if(customMapInfo==null||current==null||current!=eudOptionsSetup107)return false;
    if(!modal.equals("map-text-language")&&!current.useMapSettings)return false;
    return eudOptionsRoom107?page.equals("nearby")&&nearbyStage.equals("lobby")&&!nearby.closed&&!nearby.playing&&nearby.countdown==0:page.equals("custom");
  }

  private boolean eudProfileEditable107() {
    return eudOptionsAvailable107()&&eudOptionsSetup107.useMapSettings
        &&(!eudOptionsRoom107||nearby.host&&!nearby.resuming);
  }

  private void openEudOptions107(boolean room) {
    openEudOptions107(room,false);
  }

  private void openMapTextLanguage107() {
    if(mapTextLanguageAvailable107())openEudOptions107(page.equals("nearby"),true);
  }

  private void openEudOptions107(boolean room,boolean languageOnly) {
    eudOptionsRoom107=room;eudOptionsSetup107=eudOptionsSetup107();
    String previous=modal;modal=languageOnly?"map-text-language":"eud-options";
    if(glue==null||!eudOptionsAvailable107()) {modal=previous;eudOptionsSetup107=null;return;}
    eudOptionsReturn107=languageOnly&&previous.equals("map-details")?"map-details":"";
    if(chatEditing)closeChat();
    cancelGesture();buttons.clear();menuCaptions.clear();
  }

  private void closeEudOptions107() {
    boolean returnToDetails=eudOptionsReturn107.equals("map-details")&&eudOptionsAvailable107();
    cancelGesture();buttons.clear();menuCaptions.clear();
    modal=returnToDetails?"map-details":"";eudOptionsSetup107=null;eudOptionsReturn107="";
  }

  private void setEudProfile107(int value) {
    if((value!=1&&value!=2)||!eudProfileEditable107())return;
    MatchSetup setup=eudOptionsSetup107;
    if(setup.eudTiming99==value)return;
    try {
      if(eudOptionsRoom107)nearby.changeEudTiming(value);
      else setup.eudTiming99=value;
      rememberEudTiming(setup);
    } catch(Exception e) {if(nearby!=null)nearby.fail(e.getMessage());}
  }

  private int preferredEudOptions109(File map) {
    int fallback=EudMapProfile171.options(preferredEudProfile171(map));
    int value=prefs.getInt("custom-eud-options109:"+(map==null?"":map.getName()),fallback);
    return value>=0&&value<=3?value:fallback;
  }

  private void setEudOptions109(int value) {
    if(value<0||value>3||!eudProfileEditable107())return;
    MatchSetup setup=eudOptionsSetup107;if(setup.eudOptions109==value)return;
    try {
      if(eudOptionsRoom107)nearby.changeEudOptions109(value);else setup.eudOptions109=value;
      prefs.edit().putInt("custom-eud-options109:"+(customMap==null?"":customMap.getName()),setup.eudOptions109).apply();
    } catch(Exception e) {if(nearby!=null)nearby.fail(e.getMessage());}
  }

  private void refreshMapText107() throws IOException {
    if(customMapScenario107==null)return;
    // Re-decode only presentation. Never reset the selected roster or reopen
    // the archive while a lobby owns a prepared native match.
    NativeMapInfo info=NativeMapInfo.parse(customMapScenario107,GameLanguage.mapCharset());
    customMapInfo=info;
    customName=NativeArt.clean(info.title);
    if(customName.isEmpty())customName=NativeMaps.label(inspectedMap107);
    customDescription=NativeArt.clean(info.description);
    mapDetailsText=null;mapDetailsOffset=0;listVelocity=0;
  }

  private void setMapTextLanguage107(String code) {
    if(!eudOptionsAvailable107()||customMapInfo.usesEud||!(code.equals("auto")||code.equals("ko")||code.equals("western")||code.equals("ru")||code.equals("zh")||code.equals("zh-TW")||code.equals("ja")))return;
    String previous=GameLanguage.mapTextCode();
    if(previous.equals(code))return;
    try {
      GameLanguage.selectMapText(code);refreshMapText107();
      // A prepared lobby already has its presenter even while peers are still
      // transferring map/save data and the room-wide ready flag is false.
      // Recreate that unopened presenter so its captured charset matches the
      // local choice. This changes no synchronized state or lobby settings.
      if(eudOptionsRoom107&&campaign!=null&&nearby.localSlot>=0&&nearby.localSlot<12)
        campaign=new NativeCampaign(NativeBridge.chk(),nearby.localSlot,true);
      prefs.edit().putString("custom-map-text-language",code).apply();
    } catch(Exception e) {
      GameLanguage.selectMapText(previous);
      try {refreshMapText107();}catch(IOException ignored) {}
      hint=e.getMessage();hintUntil=clock+4000;
    }
  }

  private MatchSetup newCustomSetup113(boolean multiplayer) {
    MatchSetup setup=new MatchSetup(multiplayer);
    MatchPreferences161.read(prefs.getString(MatchPreferences161.KEY,"")).apply(setup);
    int options=prefs.getInt("custom-match-options113",0);
    setup.matchOptions113=MatchSetup.validMatchOptions113(options)?options:0;
    return setup;
  }

  private void rememberMatchChoices161(MatchSetup setup) {
    // Store explicit local edits only. Loading a save, replay or remote lobby
    // must never replace the user's next-match defaults.
    if(setup==null||activeGame||replayGame)return;
    boolean local=page.equals("custom")&&setup==(multiplayerSetup?nearbySetup:customSetup);
    boolean host=page.equals("nearby")&&nearby!=null&&nearby.host&&!nearby.resuming&&setup==nearby.setup;
    if(!local&&!host)return;
    MatchPreferences161 choices=MatchPreferences161.read(prefs.getString(MatchPreferences161.KEY,""));
    choices.capture(setup);
    prefs.edit().putString(MatchPreferences161.KEY,choices.serialize()).apply();
  }

  private void rememberGameSpeed161(double value) {
    if(!activeGame||missionCode!=0||multiplayerGame||replayGame)return;
    for(int i=0;i<MatchSetup.FRAME_MS.length;i++)if(value==MatchSetup.FRAME_MS[i]) {
      MatchPreferences161 choices=MatchPreferences161.read(prefs.getString(MatchPreferences161.KEY,""));
      choices.rememberSpeed(i);
      prefs.edit().putString(MatchPreferences161.KEY,choices.serialize()).apply();
      return;
    }
  }

  private int matchOptionsForMap114(MatchSetup previous,boolean ums) {
    // New authored matches use map rules. Preserve existing save/replay options
    // at their restore paths; this helper is only for browser selections.
    if(ums)return 0;
    return previous.useMapSettings?newCustomSetup113(multiplayerSetup).matchOptions113:previous.matchOptions113;
  }

  private MatchSetup currentMatchOptionsSetup113() {
    return matchOptionsRoom113?(nearby==null?null:nearby.setup):(multiplayerSetup?nearbySetup:customSetup);
  }
  private void prepareNearbyAfterFrame135() {
    if(nearby==null)return;
    // Generic page/modal transitions must not leave a hidden editor holding
    // validation. A suspended visible editor stays open and resumes normally.
    if(!page.equals("nearby")||!nearbyStage.equals("lobby")||!modal.equals("match-options")
        ||!matchOptionsRoom113||matchOptionsSetup113!=nearby.setup)nearby.endMatchOptions135();
    nearby.preparePending135();
  }
  private boolean matchOptionsAvailable113() {
    MatchSetup current=currentMatchOptionsSetup113();
    if(current==null||current!=matchOptionsSetup113||current.useMapSettings)return false;
    return matchOptionsRoom113?page.equals("nearby")&&nearbyStage.equals("lobby")&&!nearby.closed&&!nearby.playing&&nearby.countdown==0:page.equals("custom");
  }
  private boolean matchOptionsEditable113() {
    return matchOptionsAvailable113()&&(!matchOptionsRoom113||nearby.host&&!nearby.resuming);
  }
  private void drawMatchOptionsButton113(Canvas c,MatchSetup setup,boolean room,boolean enabled) {
    if(showEudOptionsButton107(setup))
      redButton(c,"EUD options",410,57,190,20,()->openEudOptions107(room),enabled);
    else if(setup!=null&&!setup.useMapSettings)
      redButton(c,"Match Options",410,57,190,20,()->openMatchOptions113(room),enabled);
  }
  private void openMatchOptions113(boolean room) {
    matchOptionsRoom113=room;matchOptionsSetup113=currentMatchOptionsSetup113();
    if(glue==null||!matchOptionsAvailable113()){matchOptionsSetup113=null;return;}
    if(chatEditing)closeChat();
    if(matchOptionsRoom113&&matchOptionsEditable113())nearby.beginMatchOptions135();
    cancelGesture();modal="match-options";resetDesktop(false);buttons.clear();menuCaptions.clear();
  }
  private void closeMatchOptions113() {
    if(matchOptionsRoom113&&nearby!=null)nearby.endMatchOptions135();
    cancelGesture();modal="";matchOptionsSetup113=null;buttons.clear();menuCaptions.clear();
  }
  private void toggleMatchOption113(int option) {
    if(!matchOptionsEditable113())return;
    MatchSetup setup=matchOptionsSetup113;
    if(option==0&&setup.useMapSettings)return;
    int next=option==0?setup.matchOptions113:setup.matchOptions113^option;
    boolean heroes=option==0?!setup.heroMode:setup.heroMode;
    try {
      if(matchOptionsRoom113)nearby.changeMatchOptions113(next,heroes);
      else {setup.matchOptions113=next;setup.heroMode=heroes;}
      prefs.edit().putInt("custom-match-options113",setup.matchOptions113).apply();
    } catch(Exception e) {hint=e.getMessage();closeMatchOptions113();modal="map-error";}
  }
  private void setExpandedLarvaSelection114(boolean expanded) {
    if(!matchOptionsEditable113())return;
    if(matchOptionsSetup113.matchOption113(MatchSetup.EXPANDED_LARVA_SELECTION113)!=expanded)
      toggleMatchOption113(MatchSetup.EXPANDED_LARVA_SELECTION113);
  }
  private void drawMapPopupBackground114(Canvas c,float x,float y,int width,int height) {
    // Match the map-thumbnail information popup's neutral translucent backing.
    dimBackground134(c, 0x38000000);
    paint.setColor(0xd0000000);c.drawRect(x,y,x+width,y+height,paint);
    redBorder(c,x,y,width,height,false);redBorder(c,x+3,y+3,width-6,height-6,false);
  }
  private boolean drawMatchOptions113(Canvas c) {
    if(!modal.equals("match-options"))return false;
    if(glue==null||!matchOptionsAvailable113()){closeMatchOptions113();return true;}
    MatchSetup setup=matchOptionsSetup113;boolean editable=matchOptionsEditable113();
    float x=(logicalWidth-500)/2f,y=22;int height=436;
    drawMapPopupBackground114(c,x,y,500,height);
    uiLine(c,PortText.text("Match Options"),glue.large,x+20,y+14,460,28,1,2);
    drawEudOption107(c,"Hero Mode",x+20,y+46,460,28,()->toggleMatchOption113(0),editable,setup.heroMode);
    boolean expanded=setup.matchOption113(MatchSetup.EXPANDED_LARVA_SELECTION113);
    drawMatchRadio135(c,"Selected Hatchery (up to 3)",x+20,y+84,460,28,()->setExpandedLarvaSelection114(false),editable,!expanded);
    drawMatchRadio135(c,"All Hatcheries (up to 12)",x+20,y+116,460,28,()->setExpandedLarvaSelection114(true),editable,expanded);
    body(c,PortText.text("Choose larvae from one Hatchery or up to 12 across all your Hatcheries."),x+20,y+150,460,30);
    drawEudOption107(c,"SC2-style larva morphing",x+20,y+184,460,28,()->toggleMatchOption113(MatchSetup.SINGLE_LARVA_MORPH113),editable,setup.matchOption113(MatchSetup.SINGLE_LARVA_MORPH113));
    body(c,PortText.text("SC2-style morphing uses one larva per press."),x+20,y+216,460,30);
    drawEudOption107(c,"Workers harvest at match start",x+20,y+250,460,28,()->toggleMatchOption113(MatchSetup.AUTO_HARVEST113),editable,setup.matchOption113(MatchSetup.AUTO_HARVEST113));
    body(c,PortText.text("Only idle starting workers auto-harvest."),x+20,y+282,460,30);
    drawEudOption107(c,"Smart casting",x+20,y+316,460,28,()->toggleMatchOption113(MatchSetup.SMART_CAST113),editable,setup.matchOption113(MatchSetup.SMART_CAST113));
    body(c,PortText.text("Smart casting uses one eligible caster per cast."),x+20,y+348,460,30);
    if(!editable)uiLine(c,PortText.text(matchOptionsRoom113&&nearby.resuming?"These options are saved with the match.":"Only the host can change match options."),glue.small,x+20,y+378,460,14,0,2);
    redButton(c,"Close",x+170,y+height-44,160,28,this::closeMatchOptions113,true);
    return true;
  }

  private void drawMatchRadio135(Canvas c,String label,float x,float y,int width,int height,Runnable action,boolean enabled,boolean selected) {
    paint.setColor(selected?0xf0201714:0xc0080b10);c.drawRect(x+1,y+1,x+width-1,y+height-1,paint);
    redBorder(c,x,y,width,height,selected);
    paint.setColor(!enabled?0xff73798b:selected?0xffb8e080:0xff6d9b59);
    paint.setStyle(Paint.Style.STROKE);paint.setStrokeWidth(1);
    c.drawCircle(x+16,y+height/2f,6,paint);
    paint.setStyle(Paint.Style.FILL);
    if(selected)c.drawCircle(x+16,y+height/2f,3,paint);
    queueMenuButton(new RectF(x,y,x+width,y+height),action,enabled,label,false,
        shown->uiLine(c,shown,glue.small,x+34,y,width-42,height,0,enabled?(selected?4:menuColor(x,y,width,height,true)):5));
  }

  private void drawEudOption107(Canvas c,String label,float x,float y,int width,int height,Runnable action,boolean enabled,boolean selected) {
    paint.setColor(selected?0xf0201714:0xc0080b10);c.drawRect(x+1,y+1,x+width-1,y+height-1,paint);
    redBorder(c,x,y,width,height,selected);
    paint.setColor(!enabled?0xff73798b:selected?0xffb8e080:0xff6d9b59);
    paint.setStyle(Paint.Style.STROKE);paint.setStrokeWidth(1);
    float middle=y+height/2f;
    c.drawRect(x+10,middle-6,x+22,middle+6,paint);
    if(selected) {
      paint.setStrokeWidth(2);
      c.drawLine(x+12,middle,x+15,middle+3,paint);
      c.drawLine(x+15,middle+3,x+20,middle-3,paint);
      paint.setStrokeWidth(1);
    }
    paint.setStyle(Paint.Style.FILL);
    queueMenuButton(new RectF(x,y,x+width,y+height),action,enabled,label,false,
        shown->uiLine(c,shown,glue.small,x+34,y,width-42,height,0,enabled?(selected?4:menuColor(x,y,width,height,true)):5));
  }

  private boolean drawEudOptions107(Canvas c) {
    if(!modal.equals("eud-options")&&!modal.equals("map-text-language"))return false;
    if(glue==null||!eudOptionsAvailable107()){closeEudOptions107();return true;}
    boolean languageOnly=modal.equals("map-text-language"),editable=eudProfileEditable107();
    float x=(logicalWidth-500)/2f,y=62;int height=356;
    drawMapPopupBackground114(c,x,y,500,height);
    uiLine(c,PortText.text(languageOnly?"Map text language":"EUD options"),glue.large,x+20,y+16,460,28,1,2);
    if(!languageOnly) {
      uiLine(c,PortText.text("Compatibility profile"),glue.small,x+20,y+50,460,20,0,2);
      drawMatchRadio135(c,"Classic 1.16.1",x+20,y+76,224,30,()->setEudProfile107(1),editable,eudOptionsSetup107.eudTiming99==1);
      drawMatchRadio135(c,"Modern",x+256,y+76,224,30,()->setEudProfile107(2),editable,eudOptionsSetup107.eudTiming99==2);
      String help=editable?"Match the map's timing. Modern is not faster.":nearby.resuming?(eudOptionsSetup107.eudTiming99==0?"Saved profile: Legacy StarDroid":"This profile is saved with the match."):"Only the host can change the profile.";
      body(c,PortText.text(help),x+20,y+110,460,30);
      int options=eudOptionsSetup107.eudOptions109;
      drawMatchRadio135(c,"Classic wireframes",x+20,y+152,224,30,()->setEudOptions109(options&~2),editable,(options&2)==0);
      drawMatchRadio135(c,"64-bit wireframes",x+256,y+152,224,30,()->setEudOptions109(options|2),editable,(options&2)!=0);
      body(c,PortText.text("Wireframe layout (must match map)"),x+20,y+188,460,30);
      drawEudOption107(c,"Continue after EUD errors",x+20,y+228,460,30,()->setEudOptions109(options^1),editable,(options&1)!=0);
      body(c,PortText.text("Skips unsupported operations. Map logic may break.")+"\n"+PortText.text("Some errors still stop the map."),x+20,y+264,460,46);
    }
    if(languageOnly) {
      float languagesY=y+72;
      String[] codes={"auto","western","ru","zh","zh-TW","ko","ja"};
      String[] labels={"Automatic","Western European","Русский","简体中文","繁體中文","한국어","日本語"};
      for(int i=0;i<codes.length;i++) {
        final String code=codes[i];
        drawMatchRadio135(c,labels[i],x+20+(i%2)*236,languagesY+(i/2)*50,224,30,()->setMapTextLanguage107(code),true,GameLanguage.mapTextCode().equals(code));
      }
      body(c,PortText.text("UTF-8 text is detected automatically."),x+20,y+262,460,32);
    }
    redButton(c,"Close",x+170,y+height-44,160,28,this::closeEudOptions107,true);
    return true;
  }
  private String mapTeamName(int force) {
    if(force<0||force>=4)return "";
    String fallback="Team "+(force+1);
    String name=customMapInfo==null?"":customMapInfo.forceNames[force];
    if(name==null)return PortText.text(fallback);
    name=name.replace('\n',' ').replace('\t',' ').trim();
    // StarEdit's unchanged names are presentation defaults, not authored titles.
    if(name.isEmpty()||name.equalsIgnoreCase("Force "+(force+1))||name.equals(fallback))return PortText.text(fallback);
    return name;
  }

  private void drawMapTeam(Canvas c,int force,float x,float y,int width,int height) {
    String label=java.text.Normalizer.normalize(mapTeamName(force),java.text.Normalizer.Form.NFC);NativeArt.Font font=glue.small;
    int size=0;for(int i=0;i<label.length();){int cp=label.codePointAt(i);size+=font.advance(cp);i+=Character.charCount(cp);}
    if(size>width||font.height>height)font=glue.tiny;
    int maximum=Math.min(2,Math.max(1,(height+1)/(font.height+1)));
    ArrayList<String> lines=new ArrayList<>();
    while(!label.isEmpty()&&lines.size()<maximum) {
      int end=0,lastSpace=-1;size=0;
      while(end<label.length()){int cp=label.codePointAt(end),advance=font.advance(cp);if(size+advance>width)break;if(cp==' ')lastSpace=end;size+=advance;end+=Character.charCount(cp);}
      if(end==label.length()){lines.add(label);break;}
      if(lines.size()+1==maximum) {
        int dots=font.advance('.')*3;
        while(end>0&&size+dots>width){int cp=label.codePointBefore(end);end-=Character.charCount(cp);size-=font.advance(cp);}
        lines.add(label.substring(0,end).trim()+"...");break;
      }
      if(lastSpace>0)end=lastSpace;
      if(end==0)break;
      lines.add(label.substring(0,end).trim());label=label.substring(end).trim();
    }
    // Draw authored names literally: a map team called "Random", for example,
    // must not become a translated UI command or acquire a keyboard mnemonic.
    c.save();c.clipRect(x,y,x+width,y+height);
    float top=y+Math.max(0,(height-lines.size()*(font.height+1)+1)/2f);
    for(String line:lines) {
      size=0;for(int i=0;i<line.length();){int cp=line.codePointAt(i);size+=font.advance(cp);i+=Character.charCount(cp);}
      float left=x+(width-size)/2f;
      for(int i=0;i<line.length();){int ch=line.codePointAt(i);i+=Character.charCount(ch);Bitmap glyph=font.glyph(ch,2);if(glyph!=null)RemasteredArt.draw(c, glyph,left,top,NativeArt.PIXELS);left+=font.advance(ch);}
      top+=font.height+1;
    }
    c.restore();
  }

  private String mapTeamSummary() {
    if(customMapInfo==null)return "";
    boolean[] used=new boolean[4];boolean named=false;
    for(int i=0;i<8;i++){int owner=customMapInfo.owners[i],force=customMapInfo.forces[i];if((owner==1||owner==2||owner==5||owner==6)&&force>=0&&force<4)used[force]=true;}
    for(int i=0;i<4;i++)if(used[i]&&!mapTeamName(i).equals(PortText.text("Team "+(i+1))))named=true;
    if(!named)return "";
    StringBuilder value=new StringBuilder(PortText.text("Teams"));
    for(int i=0;i<4;i++)if(used[i]){String fallback=PortText.text("Team "+(i+1)),name=mapTeamName(i);value.append('\n').append(fallback);if(!name.equals(fallback))value.append(": ").append(name);}
    return value.append("\n\n").toString();
  }

  private void uiLine(Canvas c,String label,NativeArt.Font font,float x,float y,int width,int height,int align,int color){
    c.save();c.clipRect(x,y,x+width,y+height);font.draw(c,MenuHotkeys.paintCaption(font,MenuHotkeys.fit(font,label,width),color),x,y+Math.max(0,(height-font.height)/2f),width,align,color,0);c.restore();
  }
  private boolean menuHot(float x,float y,float w,float h){return pendingScreen==null && (modal.isEmpty()||modal.startsWith("profile-")||modal.equals("campaign-advisory153")||modal.equals("map-error")||(modal.equals("map-details")||modal.equals("map-options113")||modal.equals("replay-options162")||modal.equals("map-delete113")||modal.equals("map-import")||modal.equals("lobby-colors")||modal.equals("match-options")||modal.equals("eud-options")||modal.equals("map-text-language"))&&!menuBehindModal) && menuHoverX>=x && menuHoverX<x+w && menuHoverY>=y && menuHoverY<y+h;}
  private int menuColor(float x,float y,float w,float h,boolean enabled){return !enabled?5:menuHot(x,y,w,h)?4:3;}
  private void redBorder(Canvas c,float x,float y,float w,float h,boolean selected){
    paint.setColor(selected?0xffd92b24:0xff861414);
    // Three-pixel inset corners match the original fine red menu outlines.
    c.drawRect(x+3,y,x+w-3,y+1,paint);c.drawRect(x+3,y+h-1,x+w-3,y+h,paint);
    c.drawRect(x,y+3,x+1,y+h-3,paint);c.drawRect(x+w-1,y+3,x+w,y+h-3,paint);
    for(int i=1;i<3;i++){c.drawRect(x+3-i,y+i,x+4-i,y+i+1,paint);c.drawRect(x+w-4+i,y+i,x+w-3+i,y+i+1,paint);c.drawRect(x+3-i,y+h-i-1,x+4-i,y+h-i,paint);c.drawRect(x+w-4+i,y+h-i-1,x+w-3+i,y+h-i,paint);}
  }
  private void redButton(Canvas c,String label,float x,float y,int w,int h,Runnable action,boolean enabled){
    redButton(c,label,x,y,w,h,action,enabled,false);
  }

  private void redNavigationButton(Canvas c,String label,float x,float y,int w,int h,Runnable action,boolean enabled){
    redButton(c,label,x,y,w,h,action,enabled,true);
  }

  private void mapSettingButton(Canvas c,String label,float x,float y,int w,int h,Runnable action,boolean enabled) {
    // Disabled classic glyphs need a dark backing over the planet artwork.
    if(!enabled){paint.setColor(0xb8000000);c.drawRect(x+1,y+1,x+w-1,y+h-1,paint);}
    redButton(c,label,x,y,w,h,action,enabled);
  }

  private void redButton(Canvas c,String label,float x,float y,int w,int h,Runnable action,boolean enabled,boolean navigation){
    final NativeArt.Font preferred=h<28?glue.dialogue:glue.large;
    redBorder(c,x,y,w,h,false);
    queueMenuButton(new RectF(x,y,x+w,y+h),action,enabled,label,navigation,
        shown->{
          // Automatic shortcuts may add a suffix after translation. Choose the
          // font from that final caption so the setting itself stays readable.
          NativeArt.Font font=preferred.measure(shown)>w-8?glue.small:preferred;
          uiLine(c,shown,font,x+4,y,w-8,h,1,menuColor(x,y,w,h,enabled));
        });
  }

  private boolean mapExpansion116(){return multiplayerSetup?nearbyExpansion:expansion;}
  private void requireMapExpansion116(boolean bw)throws IOException {
    if(customMapInfo==null)throw new IOException("Choose a readable map.");
    MapExpansion116.require(customMapInfo.expansionRequirement116,bw);
  }

  private void showCustom() {
    screen("custom", "glucustm", "palnl", true);
    mapImportStatus="";if(!GameDataOperation.busy())installBundledMaps();
    mapFilter113=Math.max(0,Math.min(NativeMapCatalog113.FILTERS.length-1,prefs.getInt("map-filter113",0)));
    mapSort113=Math.max(0,Math.min(NativeMapCatalog113.SORTS.length-1,prefs.getInt("map-sort113",0)));
    mapCatalog113=NativeMapCatalog113.entries(gameFiles);customMaps=NativeMapCatalog113.filter(mapCatalog113,mapFilter113,mapSort113,mapExpansion116());mapOffset = 0;
    customBotSlot = 1;
    if(multiplayerSetup)nearbySetup=newCustomSetup113(true);else customSetup=newCustomSetup113(false);
    String last = prefs.getString("custom-map", "");
    File selected = null;
    for (File file : customMaps) if (file != null && file.getName().equals(last)) selected = file;
    if(!customMaps.contains(selected)&&!customMaps.isEmpty())selected=customMaps.get(0);
    if(!customMaps.isEmpty())selectCustomMap(selected);else clearMapPreview113();
    mapOffset = Math.min(mapMaxOffset(),Math.max(0,customMaps.indexOf(customMap))*22);
    if(!mapExpansion116()||mapFilter113!=0)indexMapCatalog113();
  }

  private void selectCustomMap(File map) {
    try {
      if(map==null){File old=customMap;customMap=null;try{inspectMap(nearbySourceMap());}finally{customMap=old;}}
      else inspectMap(map);
      if(map!=null&&NativeMaps.owns113(gameFiles,map))try{NativeMapCatalog113.remember(map,customMapInfo);}catch(IOException ignored){}
      requireMapExpansion116(mapExpansion116());
      MatchSetup prior=multiplayerSetup?nearbySetup:customSetup;
      MatchSetup selected=newCustomSetup113(multiplayerSetup);selected.speed=prior.speed;selected.difficulty=prior.difficulty;selected.matchOptions113=prior.matchOptions113;
      selected.eudTiming99=preferredEudTiming(map);selected.eudOptions109=preferredEudOptions109(map);
      String key=map==null?"":map.getName();
      boolean ums=customMapInfo.umsRecommended();
      if(prefs.getString("custom-mode-map","__none__").equals(key))ums=prefs.getBoolean("custom-mode-ums",ums);
      if(!customMapInfo.meleeCompatible)ums=true;
      selected.matchOptions113=matchOptionsForMap114(prior,ums);
      if(ums)selected.setMapSettings(customMapInfo.owners,customMapInfo.races,customMapInfo.forces,multiplayerSetup,-1);
      else {if(!prior.useMapSettings)System.arraycopy(prior.colors,0,selected.colors,0,8);if(!multiplayerSetup&&prior.localObserver159&&!prior.useMapSettings)selected=prior.copy();selected.limit(customStarts);}
      if(multiplayerSetup)nearbySetup=selected;else customSetup=selected;
      if(ums)customRace=selected.races[selected.firstHumanSlot()];
      customMap = map;
      prefs.edit().putString("custom-map", map == null ? "" : map.getName()).apply();
    } catch (Exception e) { clearMapPreview113();hint = e.getMessage(); modal = "map-error"; }
  }

  private void installBundledMaps() {
    try {BundledUmsMaps.install(activity.getAssets(),gameFiles,cache);}
    catch(IOException e){mapImportStatus="Could not install sample maps: "+e.getMessage();}
  }

  private void cycleCustomMode() {
    try {
      if (customMapInfo == null) throw new IOException("Choose a readable map.");
      MatchSetup setup=multiplayerSetup?nearbySetup:customSetup;
      if(setup.useMapSettings) {
        if(!customMapInfo.meleeCompatible)throw new IOException("This map needs Use Map Settings.");
        MatchSetup melee=newCustomSetup113(multiplayerSetup);melee.speed=setup.speed;melee.difficulty=setup.difficulty;melee.matchOptions113=matchOptionsForMap114(setup,false);melee.limit(customStarts);
        if(multiplayerSetup)nearbySetup=melee;else customSetup=melee;
        customRace=melee.races[0];setup=melee;
      } else if(setup.teamGame) {
        MatchSetup ums=new MatchSetup(multiplayerSetup);ums.speed=setup.speed;ums.difficulty=setup.difficulty;ums.matchOptions113=matchOptionsForMap114(setup,true);
        ums.eudTiming99=preferredEudTiming(customMap);ums.eudOptions109=preferredEudOptions109(customMap);
        ums.setMapSettings(customMapInfo.owners,customMapInfo.races,customMapInfo.forces,multiplayerSetup,-1);
        if(multiplayerSetup)nearbySetup=ums;else customSetup=ums;
        customRace=ums.races[ums.firstHumanSlot()];setup=ums;
      } else setup.cycleMode();
      prefs.edit().putString("custom-mode-map",customMap==null?"":customMap.getName()).putBoolean("custom-mode-ums",setup.useMapSettings).apply();
    }catch(Exception e){hint=e.getMessage();modal="map-error";}
  }

  private void customLabel(Canvas c, int id, String label, NativeArt.Font font, int align) {
    NativeArt.Widget w = glue.layout.get(id);
    if (w != null) uiLine(c,label,font,w.x,w.y,w.w,w.h,align,2);
  }

  private void drawMapThumbnail(Canvas c,float x,float y,int width,int height) {
    paint.setColor(0xff05080c);c.drawRect(x-2,y-2,x+width+2,y+height+2,paint);
    if(mapThumbnail!=null) {
      MapDetailsLayout.Bounds fitted=MapDetailsLayout.contain(new MapDetailsLayout.Bounds(x,y,width,height),mapThumbnail.getWidth(),mapThumbnail.getHeight());
      RemasteredArt.draw(c, mapThumbnail,null,new RectF(fitted.left,fitted.top,fitted.right,fitted.bottom),NativeArt.mapPreviewPaint136());
    } else uiLine(c,mapPreviewError.isEmpty()?"Preview unavailable":mapPreviewError,glue.small,x+4,y+(height-18)/2f,width-8,18,1,2);
  }

  private void drawMapDetailsThumbnail(Canvas c,float x,float y,int width,int height) {
    drawMapThumbnail(c,x,y,width,height);
    redBorder(c,x-3,y-3,width+6,height+6,customMapInfo!=null&&menuHot(x-3,y-3,width+6,height+6));
    add(new RectF(x-3,y-3,x+width+3,y+height+3),this::openMapDetails,customMapInfo!=null);
  }

  private void openMapDetails() {
    if(customMapInfo==null||glue==null)return;
    if(chatEditing)closeChat();
    cancelGesture();buttons.clear();menuCaptions.clear();
    mapDetailsOffset=0;modal="map-details";
  }

  private void closeMapDetails() {
    cancelGesture();buttons.clear();menuCaptions.clear();modal="";
  }

  private void prepareMapDetailsText(MapDetailsLayout layout) {
    int width=(int)layout.description.width();
    String warning=customMapInfo==null?"":!customMapInfo.unsupportedFeatures.isEmpty()?customMapInfo.unsupportedFeatures:customMapInfo.eudWarning;
    // Long map descriptions are wrapped once when the content/font changes.
    if(mapDetailsFont!=glue.small||mapDetailsTextWidth!=width||!customDescription.equals(mapDetailsText)||!warning.equals(mapDetailsWarning)) {
      mapDetailsFont=glue.small;mapDetailsTextWidth=width;mapDetailsText=customDescription;mapDetailsWarning=warning;
      String value=mapTeamSummary()+(customDescription.trim().isEmpty()?PortText.text("No description provided."):customDescription);
      if(!warning.isEmpty())value+="\n\n"+PortText.text("Compatibility")+"\n"+warning;
      mapDetailsLineHeight=Math.max(15,glue.small.height+3);
      mapDetailsLines=glue.small.lines(value,width);
    }
    mapDetailsOffset=MapDetailsLayout.clampOffset(mapDetailsOffset,mapDetailsMaxOffset());
  }

  private float mapDetailsMaxOffset() {
    return MapDetailsLayout.maxOffset(mapDetailsLines.size(),mapDetailsLineHeight,new MapDetailsLayout(logicalWidth).description.height());
  }

  private void scrollMapDetails(float distance) {
    listVelocity=0;
    mapDetailsOffset=MapDetailsLayout.clampOffset(mapDetailsOffset+distance,mapDetailsMaxOffset());
  }

  private boolean drawMapDetails(Canvas c) {
    if(!modal.equals("map-details")||glue==null)return false;
    MapDetailsLayout layout=new MapDetailsLayout(logicalWidth);
    prepareMapDetailsText(layout);
    MapDetailsLayout.Bounds frame=layout.panel;
    drawMapPopupBackground114(c,frame.left,frame.top,(int)frame.width(),(int)frame.height());
    MapDetailsLayout.Bounds heading=layout.heading,title=layout.title,metadata=layout.metadata;
    uiLine(c,"Map Information",glue.large,heading.left,heading.top,(int)heading.width(),(int)heading.height(),1,2);
    List<String> nameLines=glue.dialogue.lines(customName,(int)title.width());
    int titleLineHeight=Math.max(glue.dialogue.height,18),titleRows=Math.max(1,(int)title.height()/titleLineHeight);
    for(int i=0;i<Math.min(titleRows,nameLines.size());i++) {
      String line=nameLines.get(i);
      if(i==titleRows-1&&nameLines.size()>titleRows) {
        while(!line.isEmpty()&&glue.dialogue.measure(line+"...")>title.width())line=line.substring(0,line.offsetByCodePoints(line.length(),-1));
        line=line.trim()+"...";
      }
      uiLine(c,line,glue.dialogue,title.left,title.top+i*titleLineHeight,(int)title.width(),titleLineHeight,1,4);
    }
    uiLine(c,customWidth+" x "+customHeight+"  ·  "+customTileset+"  ·  "+customStarts+" starting locations",glue.small,metadata.left,metadata.top,(int)metadata.width(),(int)metadata.height(),1,2);
    MapDetailsLayout.Bounds previewLabel=layout.previewLabel,descriptionLabel=layout.descriptionLabel;
    uiLine(c,"Map preview",glue.small,previewLabel.left,previewLabel.top,(int)previewLabel.width(),(int)previewLabel.height(),0,2);
    uiLine(c,"Description",glue.small,descriptionLabel.left,descriptionLabel.top,(int)descriptionLabel.width(),(int)descriptionLabel.height(),0,2);
    MapDetailsLayout.Bounds preview=layout.preview,description=layout.description;
    drawMapThumbnail(c,preview.left,preview.top,(int)preview.width(),(int)preview.height());
    redBorder(c,preview.left-3,preview.top-3,preview.width()+6,preview.height()+6,false);
    c.save();c.clipRect(description.left,description.top,description.right,description.bottom);
    int first=Math.max(0,(int)(mapDetailsOffset/mapDetailsLineHeight));
    for(int i=first;i<mapDetailsLines.size()&&i*mapDetailsLineHeight-mapDetailsOffset<description.height();i++)
      glue.small.draw(c,mapDetailsLines.get(i),description.left,description.top+i*mapDetailsLineHeight-mapDetailsOffset,0,0,2,0);
    c.restore();
    drawMapDetailsScrollbar(c,layout);
    if(mapDetailsMaxOffset()>0)uiLine(c,mapDetailsOffset>=mapDetailsMaxOffset()?"End of description":"Scroll to read more",glue.tiny,description.left,390,(int)description.width(),14,1,2);
    MapDetailsLayout.Bounds close=layout.close;
    MatchSetup setup=page.equals("nearby")?(nearby==null?nearbySetup:nearby.setup):(multiplayerSetup?nearbySetup:customSetup);
    if(!showEudOptionsButton107(setup)) {
      redButton(c,"Text language",frame.left+32,close.top,264,(int)close.height(),this::openMapTextLanguage107,mapTextLanguageAvailable107());
      redButton(c,"Close",frame.left+324,close.top,244,(int)close.height(),this::closeMapDetails,true);
    } else redButton(c,"Close",close.left,close.top,(int)close.width(),(int)close.height(),this::closeMapDetails,true);
    return true;
  }

  private void drawMapDetailsScrollbar(Canvas c,MapDetailsLayout layout) {
    float maximum=mapDetailsMaxOffset();
    if(maximum<=0)return;
    MapDetailsLayout.Bounds r=layout.scrollbar;
    glue.scrollbar(c,r.left,r.top,(int)r.height(),mapDetailsOffset/maximum);
    add(new RectF(r.left-4,r.top,r.right+4,r.top+17),()->scrollMapDetails(-mapDetailsLineHeight*3),mapDetailsOffset>0);
    add(new RectF(r.left-4,r.bottom-17,r.right+4,r.bottom),()->scrollMapDetails(mapDetailsLineHeight*3),mapDetailsOffset<maximum);
    Button bar=new Button(new RectF(r.left-4,r.top+17,r.right+4,r.bottom-17),()->{},true);bar.vertical=true;
    final long[] dragStarted={Long.MIN_VALUE};final float[] grip={0};
    bar.slider=v->{
      float max=mapDetailsMaxOffset(),position=v*bar.rect.height()-6,travel=bar.rect.height()-12;
      if(dragStarted[0]!=downAt){dragStarted[0]=downAt;float thumb=max>0?mapDetailsOffset/max*travel:0;grip[0]=Math.abs(position-thumb)<=9?position-thumb:0;}
      listVelocity=0;
      mapDetailsOffset=(v<=0?0:v>=1?1:Math.max(0,Math.min(1,(position-grip[0])/travel)))*max;
    };
    buttons.add(bar);
  }
  private float mapMaxOffset(){return Math.max(0,customMaps.size()*22-mapViewport.height());}
  private void drawMapBrowser(Canvas c) {
    mapOffset=Math.max(0,Math.min(mapMaxOffset(),mapOffset));
    c.save();c.clipRect(mapViewport);
    if(customMaps.isEmpty())uiLine(c,PortText.text("No maps match this filter."),glue.small,64,mapViewport.top+16,260,42,0,2);
    int first=(int)(mapOffset/22);
    for(int i=first;i<customMaps.size()&&i*22-mapOffset<mapViewport.height();i++) {
      final File map=customMaps.get(i);float y=mapViewport.top+i*22-mapOffset;
      glue.small.draw(c,NativeResults.fit(glue.small,NativeMaps.label(map),260),64,y+3,260,0,Objects.equals(map,customMap)?4:2,0);
      add(new RectF(60,Math.max(mapViewport.top,y),328,Math.min(mapViewport.bottom,y+22)),()->selectCustomMap(map),true);
    }
    c.restore();
    glue.scrollbar(c,332,130,110,mapMaxOffset()==0?0:mapOffset/mapMaxOffset());
    add(new RectF(328,126,352,146),()->mapOffset=Math.max(0,mapOffset-22),mapOffset>0);
    add(new RectF(328,224,352,244),()->mapOffset=Math.min(mapMaxOffset(),mapOffset+22),mapOffset<mapMaxOffset());
    Button bar=new Button(new RectF(328,146,352,224),()->{},mapMaxOffset()>0);bar.vertical=true;
    final long[] dragStarted={Long.MIN_VALUE};final float[] grip={0};
    bar.slider=v->{
      float maximum=mapMaxOffset(),position=v*bar.rect.height()-7,travel=bar.rect.height()-14;
      if(dragStarted[0]!=downAt){
        dragStarted[0]=downAt;float thumb=maximum>0?mapOffset/maximum*travel:0;
        grip[0]=Math.abs(position-thumb)<=9?position-thumb:0;
      }
      // Preserve where the finger grabbed the circle. Track taps jump directly;
      // dragging reaches both ends without changing the selected map.
      mapOffset=(v<=0?0:v>=1?1:Math.max(0,Math.min(1,(position-grip[0])/travel)))*maximum;
    };
    buttons.add(bar);
    redButton(c,"List options",128,98,124,26,this::openMapOptions113,!importingMaps);
    redButton(c,"Import",258,98,94,26,this::pickMapImport,!importingMaps&&!mapCatalogBusy113);
  }
  private void clearMapPreview113() {
    customMapScenario107=null;inspectedMap107=null;customMapProfile171=EudMapProfile171.DEFAULT;
    customMapInfo=null;customName=PortText.text("No matching maps");customDescription="";customWidth=customHeight=customStarts=0;
    customTileset="";mapPreviewError="";mapDetailsText=null;
    if(mapThumbnail!=null)mapThumbnail.recycle();mapThumbnail=null;
  }
  private void refreshMapBrowser113() {
    mapCatalog113=NativeMapCatalog113.entries(gameFiles);
    customMaps=NativeMapCatalog113.filter(mapCatalog113,mapFilter113,mapSort113,mapExpansion116());
    if(customMaps.isEmpty())clearMapPreview113();
    else if(!customMaps.contains(customMap)||customMapInfo==null)selectCustomMap(customMaps.get(0));
    mapOffset=Math.min(mapMaxOffset(),Math.max(0,customMaps.indexOf(customMap))*22);listVelocity=0;
  }
  private void indexMapCatalog113() {
    if(mapCatalogBusy113||NativeMapCatalog113.pending(mapCatalog113)==0)return;
    final GameDataOperation.Lease lease=GameDataOperation.begin("Reading map information...");
    if(lease==null){mapCatalogStatus113="Map information will refresh when the current file operation finishes.";return;}
    final File files=gameFiles;final List<NativeMapCatalog113.Entry> entries=new ArrayList<>(mapCatalog113);
    mapCatalogBusy113=true;mapCatalogStatus113="Reading map information...";
    new Thread(()->{
      try {NativeMapCatalog113.index(entries,map->NativeBridge.mapScenario(map.getPath()),(done,total)->{
        String status="Reading map information: "+done+" / "+total;
        GameDataOperation.update(lease,status);enqueue(()->mapCatalogStatus113=status);
      });}
      finally {
        GameDataOperation.finish(lease,"");enqueue(()->{
          mapCatalogBusy113=false;mapCatalogStatus113="";
          if(files.equals(gameFiles)&&page.equals("custom"))refreshMapBrowser113();
        });
      }
    },"MapCatalog113").start();
  }
  private void openMapOptions113() {
    if(!page.equals("custom")||importingMaps)return;
    cancelGesture();buttons.clear();menuCaptions.clear();mapDelete113=null;
    refreshMapBrowser113();modal="map-options113";indexMapCatalog113();
  }
  private void closeMapOptions113() {
    cancelGesture();buttons.clear();menuCaptions.clear();mapDelete113=null;modal="";
  }
  private void changeMapFilter113() {
    mapFilter113=(mapFilter113+1)%NativeMapCatalog113.FILTERS.length;
    prefs.edit().putInt("map-filter113",mapFilter113).apply();refreshMapBrowser113();indexMapCatalog113();
  }
  private void changeMapSort113() {
    mapSort113=(mapSort113+1)%NativeMapCatalog113.SORTS.length;
    prefs.edit().putInt("map-sort113",mapSort113).apply();refreshMapBrowser113();
  }
  private void requestMapDelete113(boolean all) {
    if(!page.equals("custom")||mapCatalogBusy113||importingMaps||GameDataOperation.busy())return;
    try {
      mapDelete113=all?NativeMapCatalog113.all(gameFiles):NativeMapCatalog113.selected(gameFiles,customMap,customMaps);
      if(mapDelete113.count()==0){mapDelete113=null;mapCatalogStatus113="No imported maps to delete.";return;}
      cancelGesture();buttons.clear();menuCaptions.clear();modal="map-delete113";
    }catch(IOException invalid){mapCatalogStatus113=invalid.getMessage();}
  }
  private void confirmMapDelete113() {
    if(mapDelete113==null||!page.equals("custom")||GameDataOperation.busy())return;
    cancelGesture();buttons.clear();menuCaptions.clear();
    if(!mapDelete113.finalStep()){mapDelete113.confirm();return;}
    final GameDataOperation.Lease lease=GameDataOperation.begin("Deleting maps...");if(lease==null)return;
    final NativeMapCatalog113.DeleteRequest request=mapDelete113;final File files=gameFiles;
    if(!request.confirm()){GameDataOperation.finish(lease,"");return;}
    mapDelete113=null;modal="map-options113";mapCatalogBusy113=true;mapCatalogStatus113="Deleting maps...";
    new Thread(()->{
      String result;
      try {
        NativeMapCatalog113.Deleted deleted=NativeMapCatalog113.delete(files,request);
        result=deleted.count+" maps deleted."+(deleted.failed>0?" "+deleted.failed+" could not be deleted. "+deleted.error:"");
      }catch(Exception failure){result="Could not delete maps. "+failure.getMessage();}
      final String status=result;GameDataOperation.finish(lease,status);
      enqueue(()->{
        mapCatalogBusy113=false;mapCatalogStatus113=status;mapImportStatus=status;
        if(files.equals(gameFiles)&&page.equals("custom"))refreshMapBrowser113();
      });
    },"MapDeletion113").start();
  }
  private boolean drawMapOptions113(Canvas c) {
    if(!modal.equals("map-options113")&&!modal.equals("map-delete113"))return false;
    if(glue==null||!page.equals("custom")){closeMapOptions113();return true;}
    float x=(logicalWidth-500)/2f,y=58;
    drawMapPopupBackground114(c,x,y,500,364);
    if(modal.equals("map-delete113")&&mapDelete113!=null) {
      boolean all=mapDelete113.all,finalStep=mapDelete113.finalStep();
      uiLine(c,PortText.text(all?"Delete all app maps?":"Delete selected map?"),glue.large,x+20,y+20,460,30,1,2);
      String summary=all?(finalStep?"Final confirmation: permanently remove all "+mapDelete113.count()+" imported maps from this app?":"This deletes all "+mapDelete113.count()+" imported maps, including maps hidden by the current filter."):
          "Remove "+mapDelete113.targets.get(0).name+" from this app?";
      body(c,summary+"\n\n"+PortText.text("Your original files and saved games stay intact. Import a map again to restore its app copy."),x+28,y+70,444,154);
      redButton(c,all&&!finalStep?"Continue":all?"Delete all maps":"Delete map",x+32,y+250,208,34,this::confirmMapDelete113,!GameDataOperation.busy());
      redButton(c,"Cancel",x+260,y+250,208,34,()->{mapDelete113=null;modal="map-options113";buttons.clear();},true);
      return true;
    }
    uiLine(c,PortText.text("List options"),glue.large,x+20,y+16,460,30,1,2);
    uiLine(c,PortText.text("Filter"),glue.small,x+24,y+64,100,24,0,2);
    redButton(c,NativeMapCatalog113.FILTERS[mapFilter113],x+126,y+62,350,28,this::changeMapFilter113,true);
    uiLine(c,PortText.text("Sort by"),glue.small,x+24,y+104,100,24,0,2);
    redButton(c,NativeMapCatalog113.SORTS[mapSort113],x+126,y+102,350,28,this::changeMapSort113,true);
    int imported=0;for(NativeMapCatalog113.Entry entry:mapCatalog113)if(entry.file!=null)imported++;
    String status=!mapCatalogStatus113.isEmpty()?PortText.text(mapCatalogStatus113):PortText.text("Listed maps")+": "+customMaps.size()+". "+PortText.text("EUD detection can be uncertain on protected maps.");
    body(c,status,x+24,y+146,452,72);
    boolean editable=!mapCatalogBusy113&&!importingMaps&&!GameDataOperation.busy();
    redButton(c,"Delete selected map",x+24,y+226,218,30,()->requestMapDelete113(false),editable&&customMaps.contains(customMap)&&NativeMaps.owns113(gameFiles,customMap));
    redButton(c,"Delete all app maps",x+258,y+226,218,30,()->requestMapDelete113(true),editable&&imported>0);
    redButton(c,"Close",x+164,y+304,172,30,this::closeMapOptions113,true);
    return true;
  }
  private void drawHostSummary200(Canvas c,MatchSetup setup) {
    if(glue==null || !glue.panels.containsKey(19))roomBacking199(c,33,311,324,149);
    String slots=setup.useMapSettings?"Human slots: "+setup.humanSlots():"Starting locations: "+customStarts;
    if(glue==null)roomLine199(c,slots,40,320,312,28,2);
    else uiLine(c,slots,glue.large,40,320,312,28,0,2);
    body(c,setup.useMapSettings?"The map sets player positions, computer players, teams and game rules.":
        Math.max(0,customStarts-1)+" open slots for other players. Set players, computers and positions in the lobby.",40,355,312,68);
    drawHostPassword199(c,40,430,312);
  }

  private void drawCustom(Canvas c) {
    if(glue==null){
      if(!multiplayerSetup){drawMenuUnavailable(c,this::showCampaign);return;}
      if(pendingScreen!=null)return;
      roomLine199(c,"Maps",40,68,280,24,2);
      roomLine199(c,customName.replace('\n',' '),40,108,312,36,2);
      int index=customMaps.indexOf(customMap);
      roomButton199(c,"Previous",40,154,150,28,()->selectCustomMap(customMaps.get(index-1)),index>0);
      roomButton199(c,"Next",202,154,150,28,()->selectCustomMap(customMaps.get(index+1)),index+1<customMaps.size());
      drawHostSummary200(c,nearbySetup);
      roomAction199(c,12,"Create Game",441,383,152,22,customMapInfo==null?null:()->navigate(this::createNearby),true);
      roomAction199(c,13,"Back",477,419,132,22,()->navigate(this::showNearby),true);
      return;
    }
    if(glue.exiting||!glue.transitionDone())return;
    MatchSetup setup=multiplayerSetup?nearbySetup:customSetup;boolean bw=multiplayerSetup?nearbyExpansion:expansion;
    glue.label(c,65535,bw?"Brood War":"StarCraft",true);

    customLabel(c,6,"Maps",glue.large,0);
    drawMatchOptionsButton113(c,setup,false,true);
    uiLine(c,customName.replace('\n',' '),glue.dialogue,410,80,190,24,1,2);
    drawMapDetailsThumbnail(c,441,108,128,128);
    customLabel(c,10,"Size: "+customWidth+" x "+customHeight,glue.tiny,0);
    customLabel(c,11,"Tileset: "+customTileset,glue.tiny,0);
    drawMapBrowser(c);
    uiLine(c,"Game Type",glue.small,58,250,112,18,0,2);
    redButton(c,setup.mode(),180,250,172,18,this::cycleCustomMode,customMapInfo!=null);
    if(multiplayerSetup)drawHostSummary200(c,setup);
    else drawCustomPlayers160(c,setup);
    uiLine(c,"Difficulty",glue.small,58,272,112,18,0,2);
    mapSettingButton(c,setup.useMapSettings?"Map Settings":setup.difficultyLabel112(),180,272,172,18,()->{setup.cycleDifficulty112();rememberMatchChoices161(setup);},!setup.useMapSettings);
    redButton(c,"Speed: "+MatchSetup.SPEEDS[setup.speed],410,282,190,22,()->{setup.speed=(setup.speed+1)%7;rememberMatchChoices161(setup);},true);
    if(setup.useMapSettings) {
      String message=customMapStatus140();
      // Keep status within the original panel. Full compatibility notices are
      // available beside the map description in Map Information.
      uiLine(c,message,glue.small,410,309,190,18,0,2);
    } else uiLine(c,!mapImportStatus.isEmpty()?mapImportStatus:setup.teamGame?"Same team shares vision and victory.":multiplayerSetup?"Choose settings, then create game.":"Tap slots and settings to change.",glue.tiny,410,309,190,18,0,2);
    glueButton(c,12,multiplayerSetup?"Create Game":null,()->{try{validateCustomSetup(setup,multiplayerSetup);}catch(Exception e){hint=e.getMessage();modal="map-error";return;}if(!multiplayerSetup&&customSetup.teamGame&&!customSetup.hasOpponents()){hint="Choose at least two opposing teams.";modal="map-error";return;}navigate(()->{if(multiplayerSetup)createNearby();else startSkirmish(customSetup.localObserver159?customSetup.races[0]:customRace<0?new Random().nextInt(3):customRace,customMap);});});
    glueButton(c,13,null,()->navigate(multiplayerSetup?this::showNearby:this::showCampaign));
  }

  private void drawCustomPlayers160(Canvas c,MatchSetup setup) {
    if(multiplayerSetup)return;
    for(int row=0;row<setup.localRosterRows160();row++) {
      final int slot=setup.localRosterSlot160(row);float y=315+row*19;
      if(slot==-1){
        redButton(c,selectedProfile,33,y,setup.teamGame?102:142,17,null,true);
        redButton(c,"Observer",setup.teamGame?143:183,y,setup.teamGame?80:112,17,this::openLocalRace159,true);
        continue;
      }
      if(slot<0)continue;
      final int i=slot;boolean active=setup.controllers[slot]!=0;
      if(setup.useMapSettings) {
        String name="P"+(i+1)+": "+(setup.controllers[i]==1?selectedProfile:PortText.text(setup.humanSlot(i)?"Play here":setup.computerSlot(i)?"Computer":"Map slot"));
        redButton(c,name,33,y,126,17,()->{setup.selectSoloSlot(slot);customRace=setup.races[slot];},setup.humanSlot(i));
        redButton(c,setup.humanSlot(i)||setup.computerSlot(i)?setup.raceLabel(i):"",167,y,78,17,()->{setup.races[slot]=(setup.races[slot]+1)%3;customRace=setup.races[slot];},setup.controllers[i]==1&&setup.raceSelectable(i));
        drawMapTeam(c,setup.humanSlot(i)||setup.computerSlot(i)?setup.mapForces[i]:-1,253,y,103,17);
        continue;
      }
      boolean localPlayer=slot==0&&!setup.localObserver159;
      String name=localPlayer?selectedProfile:active?"Computer":"Closed";
      redButton(c,name,33,y,setup.teamGame?102:142,17,localPlayer?null:()->setup.toggleLocalComputer160(slot),true);
      float raceX=setup.teamGame?143:183;int raceW=setup.teamGame?80:112;
      String raceName=localPlayer?(customRace<0?"Random":MatchSetup.RACES[customRace]):MatchSetup.RACES[setup.races[slot]];
      redButton(c,active?raceName:"",raceX,y,raceW,17,()->{
        if(localPlayer)openLocalRace159();
        else setup.races[slot]=(setup.races[slot]+1)%3;
        buttons.clear();
      },active);
      if(setup.teamGame)redButton(c,"Team "+setup.teams[i],231,y,58,17,()->setup.teams[slot]=setup.teams[slot]%8+1,active);
      lobbyColorButton(c,setup,slot,setup.teamGame?300:307,y,setup.teamGame?43:36,17,false,active);
    }
  }

  private String customMapStatus140() {
    if (!mapImportStatus.isEmpty()) return mapImportStatus;
    if (customMapInfo == null) return "No readable map selected.";
    if (!customMapInfo.unsupportedFeatures.isEmpty()) return customMapInfo.unsupportedFeatures;
    if (!customMapInfo.eudWarning.isEmpty()) return customMapInfo.eudWarning;
    return "Map controls game rules.";
  }

  private void drawMenuUnavailable(Canvas c, Runnable back) {
    body(c, "This screen needs readable original menu files.\nRe-import StarDat.mpq, BrooDat.mpq and Patch_rt.mpq\nfrom the same classic installation. For campaign artwork,\nre-import StarCraft.mpq or the original StarCraft Install.exe.", 45, 130, 550, 120);
    button(c, "App Options", 120, 280, 400, 36,
        () -> activity.runOnUiThread(activity::requestAppOptions), true);
    button(c, "Back", 120, 380, 400, 36, () -> navigate(back), true);
  }

  private void customSelect(Canvas c, int id, String label, Runnable action) {
    NativeArt.Widget w = glue.layout.get(id);
    if (w == null) return;
    redBorder(c,w.x,w.y,w.w,w.h,false);
    queueMenuButton(w.rect(),action,true,label,false,
        shown->uiLine(c,shown,glue.dialogue,w.x+3,w.y,w.w-6,w.h,0,action==null?2:menuColor(w.x,w.y,w.w,w.h,true)));
  }

  private boolean installed(JSONObject m) {
    if (m.has("cinematic")) return cinematicAvailable206(m.optString("cinematic"));
    return ProjectFiles.existing(gameFiles, CampaignData.filename(m.optString("id"))).isFile();
  }

  private void chooseGame(int option) {
    boolean introduction = modal.equals("intro-choose"), multiplayer=modal.equals("multiplayer-choose");
    modal = "";
    if (option == 2) return;
    boolean broodwar = option == 1;
    if(multiplayer){nearbyExpansion=broodwar;registryForMultiplayer=true;navigate(this::showRegistry);}
    else if (introduction) {
      playCinematic(broodwar ? "smk/starxintr.smk" : "smk/starintr.smk", broodwar, this::showMain, true);
    } else {
      expansion = broodwar;
      prefs.edit().putBoolean("expansion", expansion).apply();
      registryForMultiplayer=false;showRegistry();
    }
  }

  private boolean drawGameChooser(Canvas c) {
    try {
      NativeArt.PCX bg = art.pcx("glue/palmm/retail_ex.pcx", false, -1);
      NativeArt.Dialog layout = art.dialog("glugamemode");
      dimBackground134(c, 0x80000000);
      float left = (640 - bg.width) / 2f, top = (480 - bg.height) / 2f;
      RemasteredArt.draw(c, bg.image, left, top, NativeArt.PIXELS);
      int[] ids = {6, 7, 3};
      String[] labels = {"Original", "Expansion", "Cancel"};
      for (int i = 0; i < ids.length; i++) {
        NativeArt.Widget w = layout.get(ids[i]);
        if (w == null) continue;
        final int option = i;
        RectF rect = w.hit();
        rect.offset(left, top);
        // Original/Expansion are bottom-aligned labels below the two logos.
        float labelY=top+w.y+(i<2?w.h-font().height:(w.h-font().height)/2f);
        queueMenuButton(rect,()->chooseGame(option),true,MenuLabels.forWidget("glugamemode",ids[i],w,labels[i]),
            shown->text(c,shown,left+w.x,labelY,w.w,1,3));
      }
      return true;
    } catch (Exception e) {
      return false;
    }
  }

  private void drawNearbyError139(Canvas c) {
    buttons.clear();
    float x=(logicalWidth-440)/2f;panel(c,x,100,440,280);
    text(c,"Nearby Multiplayer",x+20,120,400,1,2);
    body(c,nearbyStatus,x+24,166,392,138);
    button(c,"Return to menu",x+110,328,220,32,this::showMain,true);
  }

  private void openDiplomacy151() {
    if(!activeGame||!multiplayerGame||replayGame||lastOutcome!=0)return;
    Diplomacy151 draft=Diplomacy151.read(NativeBridge.text(18));if(draft==null)return;
    cancelGesture();closeChat();resetDesktop(false);diplomacy151=draft;modal="diplomacy151";
  }

  private void diplomacyCheck151(Canvas c,float x,float y,boolean checked,boolean enabled,Runnable action) {
    paint.setColor(0xff040e26);c.drawRect(x,y,x+18,y+18,paint);
    paint.setColor(enabled?0xff91aedc:0xff536078);paint.setStyle(Paint.Style.STROKE);
    c.drawRect(x,y,x+18,y+18,paint);paint.setStyle(Paint.Style.FILL);
    if(checked) {
      paint.setColor(enabled?0xffd1be56:0xff747965);
      for(int column=-5;column<=4;column++){int row=column<-2?column+4:-column;
        c.drawRect(x+9+column,y+9+row,x+10+column,y+12+row,paint);}
    }
    add(new RectF(x-12,y-6,x+30,y+24),action,enabled);
  }

  private boolean drawDiplomacy151(Canvas c) {
    if(!modal.equals("diplomacy151"))return false;
    Diplomacy151 live=Diplomacy151.read(NativeBridge.text(18));
    if(diplomacy151==null||live==null){diplomacy151=null;modal="";return true;}
    final Diplomacy151 draft=diplomacy151;draft.refreshRoster(live);
    dimBackground134(c,0x50000000);
    float x=(logicalWidth-500)/2f,y=46;
    RemasteredArt.draw(c,hud.panel(500,388,false,true),x,y,NativeArt.PIXELS);
    uiLine(c,"Diplomacy",hud.menuLarge,x+20,y+15,460,24,1,2);
    uiLine(c,"Player",hud.menuSmall,x+26,y+52,240,20,0,2);
    uiLine(c,"Ally",hud.menuSmall,x+300,y+52,60,20,1,2);
    uiLine(c,"Shared Vision",hud.menuSmall,x+370,y+52,110,20,1,2);
    int row=0;
    for(int p=0;p<8;++p)if((draft.active&(1<<p))!=0) {
      final int slot=p;float top=y+83+row++*30;
      paint.setColor(draft.colors[p]);c.drawRect(x+26,top+4,x+37,top+15,paint);
      uiLine(c,draft.names[p],hud.menuSmall,x+45,top,240,22,0,2);
      diplomacyCheck151(c,x+321,top,(draft.allies&(1<<p))!=0,draft.editable(p),()->draft.toggleAlly(slot));
      diplomacyCheck151(c,x+416,top,(draft.vision&(1<<p))!=0,draft.editable(p),()->draft.toggleVision(slot));
    }
    diplomacyCheck151(c,x+26,y+299,draft.alliedVictory,draft.lock==0,draft::toggleVictory);
    uiLine(c,"Allied Victory",hud.menuSmall,x+54,y+298,195,22,0,2);
    String note=draft.lock==1?"Teams have fixed alliances and shared victory.":draft.lock==2?
        "Free for All does not allow alliances or shared vision.":"Each player chooses their own alliances and shared vision.";
    uiLine(c,note,hud.menuTiny,x+24,y+326,452,20,1,2);
    menuButton(c,"OK",x+96,y+351,140,26,()->{
      NativeBridge.command(48,draft.allies,draft.vision,draft.alliedVictory?1:0,draft.changed);
      diplomacy151=null;modal="";
    },true);
    menuButton(c,"Cancel",x+264,y+351,140,26,()->{diplomacy151=null;modal="";},true);
    return true;
  }

  private void drawModal(Canvas c) {
    menuBehindModal=false;
    if(modal.equals("nearby-error")) {drawNearbyError139(c);return;}
    buttons.clear();
    if(modal.startsWith("profile-")){drawProfileDialog(c);return;}
    if ((modal.equals("choose") || modal.equals("intro-choose") || modal.equals("multiplayer-choose")) && drawGameChooser(c)) return;
    if (modal.equals("missions") && drawHistory(c)) return;
    if (drawCampaignAdvisory153(c)) return;
    if (drawMapError161(c)) return;
    if (drawDiplomacy151(c)) return;
    if (drawObserverStatistics159(c)) return;
    if (drawLocalRace159(c)) return;
    if (drawEudKeys95(c)) return;
    if (drawLobbyColorPicker(c)) return;
    if (drawMatchOptions113(c)) return;
    if (drawEudOptions107(c)) return;
    if (drawMapDetails(c)) return;
    if (drawMapOptions113(c)) return;
    if (drawMapImport(c)) return;
    if (drawGamepadSettings(c)) return;
    if (drawReplayDialog(c)) return;
    if (drawSaves(c)) return;
    if (drawClassicMenu(c)) return;
    dimBackground134(c, 0x60000000);
    float x = (logicalWidth - 368) / 2f;
    panel(c, x, 56, 368, 368);
    switch (modal) {
      case "choose":
      case "intro-choose":
      case "multiplayer-choose":
        text(c, modal.equals("intro-choose") ? "Select Introduction" : "Select Game", x + 16, 77, 336, 1, 2);
        button(
            c,
            "StarCraft — Original",
            x + 28,
            137,
            312,
            48,
            () -> chooseGame(0),
            true);
        button(
            c,
            "Brood War — Expansion",
            x + 28,
            205,
            312,
            48,
            () -> chooseGame(1),
            true);
        button(c, "Cancel", x + 80, 366, 208, 30, () -> modal = "", true);
        break;
      case "missions":
        text(
            c,
            new String[] {"Zerg", "Terran", "Protoss"}[listRace] + " Campaign",
            x + 12,
            72,
            344,
            1,
            2);
        if(visibleMissions.isEmpty())
          text(c,emptyMissionReason254,x+24,198,320,1,2);
        int end = Math.min(visibleMissions.size(), listScroll + 7);
        for (int i = listScroll; i < end; i++) {
          JSONObject m = visibleMissions.get(i);
          String title = historyLabel(m);
          button(
              c,
              "",
              x + 20,
              109 + (i - listScroll) * 34,
              328,
              30,
              () -> {
                if(missionAvailable152(m))chooseMission(m);
                else message("Complete the previous mission to unlock this mission.");
              },
              installed(m));
          float row=109+(i-listScroll)*34;
          if(missionCompleted(m))drawMissionCheck(c,x+31,row+15);
          c.save();c.clipRect(x+44,row+2,x+344,row+29);
          text(c,title,x+44,row+6,296,0,missionAvailable152(m)?3:5);c.restore();
        }
        button(
            c,
            "Up",
            x + 20,
            353,
            45,
            30,
            () -> listScroll = Math.max(0, listScroll - 5),
            listScroll > 0,false);
        button(
            c,
            "Down",
            x + 75,
            353,
            45,
            30,
            () -> listScroll = Math.min(Math.max(0, visibleMissions.size() - 7), listScroll + 5),
            end < visibleMissions.size(),false);
        button(c, "Back", x + 212, 353, 136, 30, () -> modal = "", true);
        break;
      case "skirmish":
        text(c, "Custom Game", x + 18, 75, 332, 1, 2);
        button(c, "Terran", x + 35, 126, 298, 32, () -> startSkirmish(1, null), true);
        button(c, "Zerg", x + 35, 172, 298, 32, () -> startSkirmish(0, null), true);
        button(c, "Protoss", x + 35, 218, 298, 32, () -> startSkirmish(2, null), true);
        button(
            c,
            "Import a map",
            x + 35,
            264,
            298,
            32,
            this::pickMapImport,
            true,false);
        button(c, "Back", x + 80, 365, 208, 30, () -> modal = "", true);
        break;
      default:
        text(c, modal.equals("error") ? "Unable to continue" : "StarDroid", x + 18, 75, 332, 1, 2);
        body(c, hint, x + 24, 118, 320, 212);
        button(
            c,
            "App Options",
            x + 28,
            365,
            152,
            30,
            () -> activity.runOnUiThread(activity::requestAppOptions),
            true);
        button(
            c,
            "Close",
            x + 188,
            365,
            152,
            30,
            () -> {
              boolean mapError = modal.equals("map-error");
              modal = "";
              if (!activeGame && !mapError) showMain();
            },
            true);
        break;
    }
  }

  private void body(Canvas c, String s, float x, float y, int width, int height) {
    c.save();
    c.clipRect(x, y, x + width, y + height);
    NativeArt.Font f = page.equals("game") && hud != null ? hud.menuSmall : glue != null ? glue.small : null;
    if (f != null) f.draw(c, s, x, y, width, 0, 2, 16);
    else fallback(c, s, x, y, 14, 0xffc5cce3);
    c.restore();
  }


  private void volume(Canvas c, float x, String name, float value, float y, boolean isMusic) {
    text(c, name + ": " + Math.round(value * 100) + "%", x + 24, y, 320, 1, 2);
    button(
        c,
        "-",
        x + 50,
        y + 35,
        90,
        32,
        () -> {
          if (isMusic) music = Math.max(0, music - .1f);
          else effects = Math.max(0, effects - .1f);
          saveSettings();
        },
        value > 0);
    button(
        c,
        "+",
        x + 228,
        y + 35,
        90,
        32,
        () -> {
          if (isMusic) music = Math.min(1, music + .1f);
          else effects = Math.min(1, effects + .1f);
          saveSettings();
        },
        value < 1);
  }

  private final Map<String, NativeArt.Dialog> menuLayouts = new HashMap<String, NativeArt.Dialog>();

  private NativeArt.Dialog dialog(String name) {
    if (!menuLayouts.containsKey(name))
      menuLayouts.put(name, art.dialog(name));
    return menuLayouts.get(name);
  }

  private void syncAudio() {
    boolean settingsPause = (modal.startsWith("gamepad") || modal.equals("control-desktop"))
        && Arrays.asList("movie", "story", "briefing", "results").contains(page);
    boolean paused = !foreground || settingsPause || audio == null || !audio.canPlay();
    boolean mutedSpeech = page.equals("game") && NativeBridge.value(79, 0) != 0;
    NativeBridge.soundOptions223(soundFlags223,mutedSpeech,muted);
    NativeBridge.audio(paused, muted ? 0 : effects, muted ? 0 : music);
    if (cinematic != null) cinematic.syncCinematic144(paused || !surface, muted ? 0 : effects);
  }

  private void navigate(Runnable next) {
    if (pendingScreen != null) return;
    if (page.equals("results") && results != null) {
      if (!results.ready()) return;
      NativeBridge.sound(null, 57, false);
      results.exiting = true; results.animationElapsed = 0;
      pendingScreen = next; sfx("swishout");
    } else if (glue != null && glue.slide) {
      modal = "";
      glue.exiting = true;
      glue.elapsed = 0;
      pendingScreen = next;
      NativeBridge.sound(null, 62, false);
      sfx("swishout");
    } else next.run();
  }

  private void controlGroup(int group, boolean assign) {
    cancelGesture();
    // An empty slot is useful immediately: tap assigns the current selection.
    // Existing slots still recall; holding replaces an assignment.
    boolean setting=assign || NativeBridge.value(21,group)==0;
    NativeBridge.command(25,group,setting?1:0,0,0);
    int count=NativeBridge.value(21,group);
    if(setting) {
      hint=count>0?"Selection assigned to group "+group
          :"Select units, then tap an empty group or hold a group for half a second to replace it";
      hintUntil=clock+2600;
    }
    padGroup=group;
  }

  private boolean sideControlsAvailable192() {
    return SideControls192.available(physicalWidth,physicalHeight,logicalWidth,wide,
        44*touchPercent/100f,controlGroupScale(),controls.controlGroups,controls.selectionButton,
        controls.selectionButton==0?null:selectionButtonBaseRect181(),
        controls.selectionButton==0||!controls.commandModeButton?null:commandModeButtonBaseRect181());
  }
  private boolean sideControlsActive192() {return page.equals("game")&&controls.sideMargins192&&sideControlsAvailable192();}
  private float sideMargin192() {return SideControls192.margin(physicalWidth,physicalHeight,logicalWidth);}
  private RectF controlGroupRect192(int index) {
    float scale=controlGroupScale();
    if(sideControlsActive192())return SideControls192.group(sideMargin192(),logicalWidth,index,scale,
        controls.selectionButton,controls.selectionButton==0?null:selectionButtonBaseRect181(),
        controls.selectionButton==0||!controls.commandModeButton?null:commandModeButtonBaseRect181());
    int columns=controlGroupRows()==1?10:5;
    float x=8+(index%columns)*32*scale,y=2+(index/columns)*32*scale;
    return new RectF(x,y,x+28*scale,y+30*scale);
  }
  private void updateControlGroupHold192() {
    Button b=pressed;
    if(b==null||!b.controlGroup||b.controlGroupIndex192<0||!gesture.equals("button"))return;
    if(!b.rect.equals(controlGroupRect192(b.controlGroupIndex192))){cancelGesture();return;}
    if(b.enabled&&b.longAction!=null&&android.os.SystemClock.uptimeMillis()-downAt>=450) {
      // Commit while held so the player sees confirmation before lifting.
      // controlGroup cancels this gesture, preventing a recall on ACTION_UP.
      sfx("button");b.longAction.run();
    }
  }

  private int campaignTimerTop192() {
    int top = resourcePercent > 125 ? 36 : 3;
    if (controls.controlGroups && controlGroupRows() > 0)
      top = Math.max(top, Math.round(6 + (controlGroupRows() * 32 - 2) * controlGroupScale()));
    return top;
  }

  private float controlGroupScale() { return 1.2f * groupPercent / 100f; }

  private int controlGroupRows() {
    if(sideControlsActive192())return 0;
    return 8+316*controlGroupScale() > (hud == null || hud.resourceBounds113.isEmpty() ? logicalWidth-204*resourcePercent/100f : hud.resourceBounds113.left)-8 ? 2 : 1;
  }

  private void drawControlGroups(Canvas c) {
    if (!controls.controlGroups) return;
    updateControlGroupHold192();
    float scale=controlGroupScale();
    for (int i = 0; i < 10; i++) {
      final int group = (i + 1) % 10;
      RectF rect = controlGroupRect192(i);
      int count=NativeBridge.value(21,group);
      boolean hot=pressed!=null&&pressed.rect.equals(rect);
      c.save();c.translate(rect.left,rect.top);c.scale(scale,scale);
      RemasteredArt.draw(c, hud.panel(28,30,true,true),0,0,NativeArt.PIXELS);
      hud.large.draw(c,Integer.toString(group),0,count>0?1:5,28,1,hot?4:count>0?7:5,0);
      if(count>0)hud.small.draw(c,Integer.toString(count),0,19,28,1,2,0);
      c.restore();
      Button button=new Button(rect,()->controlGroup(group,false),true);
      button.longAction=()->controlGroup(group,true);
      button.controlGroup=true;button.controlGroupIndex192=i;
      buttons.add(button);
    }
  }

  private EudInput95 eudInput95;
  private final EudPause104 eudPause104=new EudPause104();
  private final EudPointer105 eudPointer105=new EudPointer105();
  private final boolean[] eudTouchHeld95=new boolean[256];
  private boolean eudAllKeys95;
  private int eudKeyPage95;

  private void refreshEudInput95() {
    eudInput95=!replayGame&&NativeBridge.value(41,0)!=0?EudInput95.parse(NativeBridge.chk()):null;
    eudAllKeys95=false;eudKeyPage95=0;eudPointer105.reset();
    if(eudInput95!=null)NativeBridge.command(44,7,0,0,0);
    for(int key=0;key<256;key++)eudTouchHeld95[key]=eudInput95!=null&&NativeBridge.value(42,key)!=0;
    // A loaded world may retain an open editor input; this fresh UI is closed.
    // Record the close in order instead of rewriting the restored simulation.
    if(chatEditing)closeChat();else if(eudChatGame101())NativeBridge.command(42,0,0,0,0);
  }

  private void clearEudInput95() {
    if(chatEditing)closeChat();
    if(eudPointer105.touchDown&&activeGame)NativeBridge.command(34,0,0,0,0);
    Arrays.fill(eudTouchHeld95,false);eudPointer105.reset();
    if(activeGame&&!replayGame&&eudInput95!=null)NativeBridge.command(40,0,0,0,0);
  }

  private void drawEudKeysButton95(Canvas c) {
    if(eudInput95==null||replayGame)return;
    boolean held=eudPointer105.touchMode!=0;for(boolean key:eudTouchHeld95)held|=key;
    // Below the largest supported two-row control-group bar, above the touch controls.
    float y=Math.max(84,4+controlGroupRows()*32*controlGroupScale());
    y=Math.min(126,y);
    float x=controls.selectionButton==1?16+44*touchPercent/100f:8;
    menuActionButton(c,held?"Map keys *":"Map keys",x,y,96,28,()->{
      cancelGesture();buttons.clear();eudKeyPage95=0;modal="eud-keys";
    },true);
  }

  private void eudKey95(int key,boolean hold) {
    if(eudInput95==null||!activeGame||replayGame)return;
    if(hold) {
      eudTouchHeld95[key]=!eudTouchHeld95[key];
      NativeBridge.command(38,key,eudTouchHeld95[key]?1:0,0,0);
    }else if(eudTouchHeld95[key]) {
      eudTouchHeld95[key]=false;NativeBridge.command(38,key,0,0,0);
    }else NativeBridge.command(39,key,0,0,0);
    buttons.clear();modal="";
  }

  private boolean drawEudKeys95(Canvas c) {
    if(modal.equals("eud-mouse"))return drawEudMouse105(c);
    if(!modal.equals("eud-keys")||hud==null)return false;
    if(eudInput95==null){modal="";return true;}
    int[] keys=eudInput95.keys(eudAllKeys95);
    EudInput95.Layout layout=new EudInput95.Layout(logicalWidth,keys.length);
    dimBackground134(c, 0x60000000);
    panel(c,layout.x,layout.y,layout.width,layout.height);
    uiLine(c,"Map keys",hud.menuLarge,layout.x+16,layout.y+12,(int)layout.width-32,26,1,2);
    int pages=Math.max(1,(keys.length+layout.perPage-1)/layout.perPage);
    eudKeyPage95=Math.max(0,Math.min(pages-1,eudKeyPage95));
    int start=eudKeyPage95*layout.perPage,end=Math.min(keys.length,start+layout.perPage);
    for(int i=start;i<end;i++) {
      final int key=keys[i],cell=i-start;float x=layout.keyX(cell),y=layout.keyY(cell);
      RectF rect=new RectF(x,y,x+layout.keyWidth,y+38);
      boolean held=eudTouchHeld95[key];
      RemasteredArt.draw(c, hud.panel(Math.round(layout.keyWidth),38,true,true),x,y,NativeArt.PIXELS);
      uiLine(c,(held?"* ":"")+EudInput95.label(key),hud.menuSmall,x+3,y,(int)layout.keyWidth-6,38,1,held?7:2);
      Button button=new Button(rect,()->eudKey95(key,false),true);
      button.longAction=()->eudKey95(key,true);buttons.add(button);
    }
    uiLine(c,"Tap a key. Hold to keep it pressed.",hud.menuSmall,layout.x+16,layout.y+layout.footer-46,(int)layout.width-32,24,1,2);
    uiLine(c,(eudKeyPage95+1)+" / "+pages,hud.menuSmall,layout.x+16,layout.y+layout.footer-18,(int)layout.width-32,16,1,2);
    float y=layout.y+layout.footer,choiceWidth=(layout.width-48)/3;
    menuActionButton(c,eudAllKeys95?"Map keys":"All keys",layout.x+16,y,choiceWidth,28,()->{eudAllKeys95=!eudAllKeys95;eudKeyPage95=0;},true);
    menuActionButton(c,"Release all",layout.x+24+choiceWidth,y,choiceWidth,28,this::clearEudInput95,true);
    menuActionButton(c,"Message",layout.x+32+choiceWidth*2,y,choiceWidth,28,()->{modal="";buttons.clear();openChat();},true);
    menuActionButton(c,"Mouse controls",layout.x+16,y+40,layout.width-32,28,()->{modal="eud-mouse";buttons.clear();},true);
    menuActionButton(c,"<",layout.x+16,layout.y+layout.footer+80,32,28,()->eudKeyPage95--,eudKeyPage95>0);
    menuActionButton(c,">",layout.x+layout.width-48,layout.y+layout.footer+80,32,28,()->eudKeyPage95++,eudKeyPage95+1<pages);
    menuButton(c,"Close",layout.x+(layout.width-160)/2,layout.y+layout.footer+80,160,28,()->modal="",true);
    return true;
  }

  private void eudPointerEvent105(int event,float x,float y) {
    if(!activeGame||replayGame||eudInput95==null||!page.equals("game"))return;
    boolean world=gamepadWorld(x,y)||eudPointer105.touchDown;
    NativeBridge.command(44,event,world?(int)(x/zoom):(int)(x*640/logicalWidth),world?(int)(y/zoom):(int)y,world?1:0);
  }

  private boolean drawEudMouse105(Canvas c) {
    if(hud==null)return false;
    if(eudInput95==null){modal="";return true;}
    float width=Math.min(488,logicalWidth-24),x=(logicalWidth-width)/2f,y=110;
    dimBackground134(c, 0x60000000);panel(c,x,y,width,260);
    uiLine(c,"Map mouse",hud.menuLarge,x+16,y+12,(int)width-32,28,1,2);
    float cell=(width-48)/3;
    for(int i=0;i<3;i++) {
      final int mode=1<<i;String label=i==0?"Left":i==1?"Right":"Middle";
      menuActionButton(c,label+(eudPointer105.touchMode==mode?" *":""),x+16+i*(cell+8),y+60,cell,32,()->{
        eudPointer105.release(this::eudPointerEvent105);eudPointer105.touchMode=mode;modal="";buttons.clear();
        hint="Map mouse: "+eudPointer105.label()+". Hold or drag on the battlefield.";hintUntil=clock+4000;
      },true);
    }
    body(c,"Choose a button, then hold or drag on the battlefield.",x+16,y+106,(int)width-32,42);
    menuActionButton(c,"Normal touch",x+16,y+160,width-32,30,()->{clearEudInput95();modal="";buttons.clear();},true);
    menuButton(c,"Back",x+(width-160)/2,y+210,160,28,()->{modal="eud-keys";buttons.clear();},true);
    return true;
  }

  private boolean eudMouseTouch105(MotionEvent event,float x,float y) {
    if(eudInput95==null||!activeGame||replayGame||!page.equals("game"))return false;
    int action=event.getActionMasked();
    if(eudPointer105.touchDown) {
      if(action==MotionEvent.ACTION_CANCEL||action==MotionEvent.ACTION_POINTER_DOWN||pendingScreen!=null||!modal.isEmpty()||chatEditing||profileEditing
          ||x<0||x>=logicalWidth||y<0||y>=480||eudPointer105.touchMode!=1&&!gamepadWorld(x,y)) {
        eudPointer105.release(this::eudPointerEvent105);NativeBridge.command(34,0,0,0,0);return true;
      }
      NativeBridge.command(0,(int)(x/zoom),(int)(y/zoom),0,0);
      if(action==MotionEvent.ACTION_UP) {
        int button=eudPointer105.touchMode==1?1:eudPointer105.touchMode==2?3:2;
        eudPointer105.touchEnd(x,y,this::eudPointerEvent105);NativeBridge.command(33,0,button,1,0);
      }else if(action==MotionEvent.ACTION_MOVE)eudPointer105.touchMove(x,y,this::eudPointerEvent105);
      return true;
    }
    if(action!=MotionEvent.ACTION_DOWN||eudPointer105.touchMode==0||pendingScreen!=null||chatEditing||profileEditing||!gamepadWorld(x,y))return false;
    cancelGesture();eudPointer105.touchStart(x,y,this::eudPointerEvent105);
    NativeBridge.command(0,(int)(x/zoom),(int)(y/zoom),0,0);
    NativeBridge.command(33,1,eudPointer105.touchMode==1?1:eudPointer105.touchMode==2?3:2,1,0);
    return true;
  }

  private RectF lowerSelectionRect149;
  private NativeHud lowerSelectionHud149;
  private long lowerSelectionKey149;

  private RectF selectionButtonRect149() {
    RectF rect=selectionButtonBaseRect181();
    return sideControlsActive192()?SideControls192.touch(sideMargin192(),logicalWidth,controls.selectionButton,rect):rect;
  }

  private RectF selectionButtonBaseRect181() {
    float size = 44 * touchPercent / 100f;
    if (!controls.lowerSelectionButton149 || hud==null)
      return SelectionButtonLayout149.bounds(logicalWidth, size, controls.selectionButton, controls.lowerSelectionButton149, null);
    long key = (long) logicalWidth << 32 | (long) touchPercent << 24
        | (long) commandPercent << 16 | controls.selectionButton << 1 | (hud.compactConsole137 ? 1 : 0);
    if (lowerSelectionRect149 == null || lowerSelectionHud149 != hud || lowerSelectionKey149 != key) {
      lowerSelectionRect149 = SelectionButtonLayout149.bounds(logicalWidth, size,
          controls.selectionButton, true, hud.selectionOcclusion113(logicalWidth));
      lowerSelectionHud149 = hud; lowerSelectionKey149 = key;
    }
    return lowerSelectionRect149;
  }

  private void drawSelectionButton(Canvas c) {
    if (controls.selectionButton == 0) return;
    RectF rect = selectionButtonRect149();
    hud.selectionButton(c, rect, oneShotSelect);
    add(rect, () -> {
      boolean next = !oneShotSelect;
      cancelGesture(); oneShotSelect = next;
      hint = next ? "Drag once to select units" : "Selection mode cancelled";
      hintUntil = clock + 1600;
    }, true);
  }

  private RectF commandModeButtonBaseRect181() {
    float size = 44 * touchPercent / 100f;
    float x = controls.selectionButton == 1 ? 8 : logicalWidth - size - 8;
    return new RectF(x, 218 - 16 - size, x + size, 202);
  }

  private void drawCommandModeButton(Canvas c) {
    if (controls.selectionButton == 0 || !controls.commandModeButton) return;
    RectF rect=commandModeButtonBaseRect181();
    if(sideControlsActive192())rect=SideControls192.touch(sideMargin192(),logicalWidth,controls.selectionButton,rect);
    hud.commandModeButton(c, rect, controls.attackTap);
    add(rect, () -> {
      cancelGesture();
      changeControls(() -> controls.attackTap = !controls.attackTap);
      hint = (controls.attackTap ? "Attack-move taps" : "Move taps")
          + (controls.groundOrders ? "" : " — ground taps are disabled in Controls");
      hintUntil = clock + 2600;
    }, true);
  }

  // OS focus loss releases held input, but is not the player's Cancel command.
  // Snapshot only a live building preview; never replay a mouse-up or build order.
  void interruptInput136() { enqueue(this::interruptInputNow136); }

  private void interruptInputNow136() {
    boolean pending = activeGame && page.equals("game") && modal.isEmpty()
        && NativeBridge.value(0, 0) == 2;
    boolean touchPlacement = placement;
    int previewX = touchPlacement || interruptedPlacement136 ? placeX : desktopMouseActive && desktopInside
        ? (int)(desktopX / zoom) : padActive ? (int)(padX / zoom) : -1;
    int previewY = touchPlacement || interruptedPlacement136 ? placeY : desktopMouseActive && desktopInside
        ? (int)(desktopY / zoom) : padActive ? (int)(padY / zoom) : -1;
    clearEudInput95();
    resetDesktop(true);
    resetGamepad();
    cancelGesture();
    if (pending && previewX >= 0 && previewY >= 0 && NativeBridge.value(0, 0) == 2) {
      placement = touchPlacement;
      interruptedPlacement136 = true;
      placeX = Math.min(previewX, Math.max(0, Math.round(logicalWidth / zoom) - 1));
      placeY = Math.min(previewY, Math.max(1, Math.round(cameraBottom(placeX * zoom) / zoom) - 1));
      parkWorldPointer137();
    }
  }

  // A confirmed touch preview owns its location independently of held input.
  // Android can deliver UP after focus/CANCEL, and every touch resets gamepad
  // input. Neither event is a request to hide the pending building.
  private void parkWorldPointer137() {
    if (!activeGame) return;
    if ((placement || interruptedPlacement136) && page.equals("game") && modal.isEmpty()
        && NativeBridge.value(0, 0) == 2) {
      placeX = Math.max(0, Math.min(placeX, Math.round(logicalWidth / zoom) - 1));
      placeY = Math.max(1, Math.min(placeY, Math.round(cameraBottom(placeX * zoom) / zoom) - 1));
      NativeBridge.command(0, placeX, placeY, 0, 0);
    } else NativeBridge.command(0, -100, -100, 0, 0);
  }

  private void cancelGesture() {
    cameraPan.reset();eudDesktopScroll102.reset();eudTouchScroll102.reset();eudPadScroll102.reset();
    gesture = "";
    oneShotSelect = false;
    pressed = null;
    commandHover.cancel();
    placement = false;
    interruptedPlacement136 = false;
    lastTapAt = 0;
    listVelocity = 0;
    scrollingList = "";
    if (activeGame) {
      NativeBridge.command(5, 0, 0, 0, 0);
      NativeBridge.command(0, -100, -100, 0, 0);
    }
  }

  private NativeCampaign campaignMissionDialogue219(int player) {
    return new NativeCampaign(NativeBridge.chk(),player,false,
        (textId,wavId)->NativeBridge.command(53,textId,wavId,0,0));
  }

  private void observeCampaignPause219() {
    if(missionCode>0 && campaign!=null && !multiplayerGame && !replayGame)
      campaign.observeMissionPause();
  }

  private void openMenu() {
    observeCampaignPause219();
    clearEudInput95();
    cancelGesture();
    modal = "menu";
  }

  private void menuButton(Canvas c, String label, float x, float y, float w, float h,
      Runnable action, boolean enabled) {
    menuButton(c,label,x,y,w,h,action,enabled,true);
  }

  private void menuActionButton(Canvas c, String label, float x, float y, float w, float h,
      Runnable action, boolean enabled) {
    menuButton(c,label,x,y,w,h,action,enabled,false);
  }

  private void menuButton(Canvas c, String label, float x, float y, float w, float h,
      Runnable action, boolean enabled, boolean navigation) {
    RemasteredArt.draw(c, hud.panel(Math.round(w), Math.round(h), true, enabled), x, y, NativeArt.PIXELS);
    boolean hot = pressed != null && pressed.rect.contains(x + w / 2, y + h / 2);
    queueMenuButton(new RectF(x,y,x+w,y+h),action,enabled,label,navigation,
        shown->uiLine(c,shown,hud.menuLarge,x+4,y,(int)w-8,(int)h,1,enabled?hot?2:3:5));
  }

  private void originalMenuButton(Canvas c, String layout, int id, String label,
      float x, float y, Runnable action, boolean enabled) {
    NativeArt.Widget w = dialog(layout).get(id);
    if (w != null) menuButton(c, MenuLabels.forWidget(layout,id,w,label),
        x + w.x, y + w.y, w.w, w.h, action, enabled);
  }

  private void option(Canvas c, String label, float x, float y, float width, Runnable action) {
    option(c,label,x,y,width,action,false);
  }

  private void navigationOption(Canvas c, String label, float x, float y, float width, Runnable action) {
    option(c,label,x,y,width,action,true);
  }

  private void option(Canvas c, String label, float x, float y, float width, Runnable action, boolean navigation) {
    RemasteredArt.draw(c, hud.panel(Math.round(width), 28, true, true), x, y, NativeArt.PIXELS);
    boolean hot = pressed != null && pressed.rect.contains(x + width / 2, y + 14);
    boolean selected = label.startsWith("> ");
    queueMenuButton(new RectF(x,y,x+width,y+28),action,true,selected?label.substring(2):label,navigation,
        shown->uiLine(c,shown,hud.menuSmall,x+8,y,(int)width-16,28,1,hot?4:selected?7:2));
  }

  private void setWideMode(int mode) {
    wide = mode != 0;
    overCamera = mode == 2;
    saveSettings();
    resizeWorld();
    activity.runOnUiThread(activity::refreshDisplayArea);
  }

  private void setZoomRange(ZoomPolicy196 range) {
    zoomRange = range;
    float next = zoomRange.limit(zoom);
    if (next != zoom) { zoom = next; resizeWorld(); }
    saveSettings();
  }

  private void radio(Canvas c, String label, boolean on, float x, float y, int width, Runnable action) {
    paint.setColor(on ? 0xffd1be56 : 0xff6282bc);
    paint.setStyle(Paint.Style.STROKE);
    c.drawCircle(x + 7, y + 10, 6, paint);
    paint.setStyle(Paint.Style.FILL);
    if (on) c.drawCircle(x + 7, y + 10, 3, paint);
    uiLine(c, label, hud.menuSmall, x + 20, y, width - 20, 23, 0, on ? 7 : 2);
    add(new RectF(x - 4, y - 4, x + width, y + 27), action, true);
  }

  private void toggle(Canvas c, String label, boolean on, float x, float y, Runnable action) {
    toggle(c, label, on, x, y, 324, action);
  }

  private void toggle(Canvas c, String label, boolean on, float x, float y, int width, Runnable action) {
    boolean hot = pressed != null && pressed.rect.contains(x + Math.min(100, width / 2), y + 8);
    if (hot) {paint.setColor(0x552f4780); c.drawRect(x - 4, y - 4, x + width, y + 23, paint);}
    paint.setColor(0xff040e26);
    c.drawRect(x, y + 2, x + 14, y + 16, paint);
    paint.setColor(on ? 0xffd1be56 : 0xff6282bc);
    paint.setStyle(Paint.Style.STROKE);
    c.drawRect(x, y + 2, x + 14, y + 16, paint);
    if (on) {
      paint.setStrokeWidth(2);
      c.drawLine(x + 2, y + 9, x + 6, y + 13, paint);
      c.drawLine(x + 6, y + 13, x + 12, y + 5, paint);
      paint.setStrokeWidth(1);
    }
    paint.setStyle(Paint.Style.FILL);
    uiLine(c, label, hud.menuSmall, x + 24, y, width - 28, 23, 0, hot ? 4 : 2);
    add(new RectF(x - 4, y - 4, x + width, y + 23), action, true);
  }

  private void slider(Canvas c, String label, float value, float x, float y,
      java.util.function.Consumer<Float> setter) {
    hud.menuSmall.draw(c, label + " " + Math.round(value * 100) + "%", x, y + 3, 150, 0, 2, 0);
    float left = x + 160, width = 160;
    paint.setColor(0xff52698d);
    c.drawRect(left - 1, y + 7, left + width + 1, y + 14, paint);
    paint.setColor(0xff040e26);
    c.drawRect(left, y + 8, left + width, y + 13, paint);
    paint.setColor(0xff91aedc);
    c.drawRect(left, y + 8, left + width * value, y + 13, paint);
    float knob = left + width * value;
    boolean hot = pressed != null && pressed.slider != null && pressed.rect.contains(left + width / 2, y + 10);
    paint.setColor(hot ? 0xffd1be56 : 0xff91aedc);
    c.drawRect(knob - 5, y + 3, knob + 5, y + 18, paint);
    paint.setColor(0xff182749);
    c.drawRect(knob - 2, y + 5, knob + 2, y + 16, paint);
    Button b = new Button(new RectF(left, y - 8, left + width, y + 28), () -> {}, true);
    b.slider = setter;
    buttons.add(b);
  }

  private void togglePcPause202() {
    if(scrClient200==null || !activeGame || lastOutcome!=0)return;
    boolean paused=NativeBridge.value(54,0)!=0;
    if(!paused&&NativeBridge.value(55,0)<=0)return;
    NativeBridge.command(43,paused?0:1,0,0,0);
  }

  private boolean drawClassicMenu(Canvas c) {
    if (!page.equals("game") || hud == null) return false;
    if (drawControlGuides136(c)) return true;
    if (modal.equals("tips") || modal.equals("objectives")) {
      float x = (logicalWidth - 392) / 2f, y = 32;
      panel(c, x, y, 392, 256);
      hud.menuLarge.draw(c, modal.equals("tips") ? "StarCraft Tips" : "Mission Objectives", x + 6, y + 9, 380, 1, 2, 0);
      c.save(); c.clipRect(x + 6, y + 34, x + 386, y + 190);
      String value = modal.equals("tips") ? tipText() : campaign == null ? "" : campaign.objectives;
      hud.menuLarge.draw(c, value, x + 6, y + 34, 380, 0, 2, 22);
      c.restore();
      if (modal.equals("tips")) {
        toggle(c, "Show Tips at Startup", prefs.getBoolean("show-tips", true), x + 20, y + 192,
            () -> prefs.edit().putBoolean("show-tips", !prefs.getBoolean("show-tips", true)).apply());
        menuButton(c, "OK", x + 20, y + 216, 104, 28, () -> {modal = startupTips ? "" : "menu"; startupTips = false;}, true);
        menuActionButton(c, "Previous Tip", x + 140, y + 216, 104, 28, () -> tipIndex = (tipIndex + tips.length - 1) % tips.length, tips.length > 0);
        menuActionButton(c, "Next Tip", x + 260, y + 216, 104, 28, () -> tipIndex = (tipIndex + 1) % tips.length, tips.length > 0);
      } else menuButton(c, "Previous (Esc)", x + 80, y + 216, 224, 28, this::modalBack, true);
      return true;
    }
    boolean sheet = Arrays.asList("sound", "speed", "video", "ui-sizes", "network", "misc", "testing", "controls", "control-select", "control-timing", "control-camera", "control-orders", "objectives").contains(modal);
    if (!sheet && !Arrays.asList("menu", "options", "end", "quit", "restart", "exit", "outcome").contains(modal)) return false;
    float x = (logicalWidth - (sheet ? 368 : 264)) / 2f - (sheet ? 0 : 4), y = modal.equals("video") || modal.equals("sound") ? 4 : 32;
    if (modal.equals("outcome")) {
      x = (logicalWidth - 288) / 2f;
      panel(c, x, 144, 288, 128);
      text(c, MatchOutcome.message(lastOutcome), x + 12, 152, 264, 1, 2);
      menuButton(c, MatchOutcome.label(lastOutcome), x + 32, 202, 224, 28, this::showResults, true);
      return true;
    }
    panel(c, x, y, sheet ? 368 : 264, modal.equals("video") ? 472 : modal.equals("sound") ? 424 : modal.equals("testing") && canRadio223() ? 366 : sheet ? 330 : 288);
    String title = modal.equals("menu") ? "Game Menu" : modal.equals("options") ? "Game Options"
        : modal.equals("sound") ? "Sound & Music" : modal.equals("speed") ? "Game Speed"
        : modal.equals("ui-sizes") ? "Interface Sizes" : modal.equals("network") ? "Network Diagnostics" : modal.equals("video") ? "Video Options" : modal.equals("misc") ? "Miscellaneous" : modal.equals("testing") ? "Cheats"
        : modal.equals("control-select") ? "Selection Settings" : modal.equals("control-timing") ? "Timing & accuracy" : modal.equals("control-camera") ? "Camera Settings"
        : modal.equals("control-orders") ? "Command Settings" : modal.startsWith("control") ? "Controls" : modal.equals("objectives") ? "Mission Objectives"
        : modal.equals("restart") ? "Restart Mission" : localObserver159()||defeatedObserver169()?"Leave game":"End Mission";
    text(c, title, x, y + 8, sheet ? 368 : 264, 1, 2);
    final float left = x;
    if (modal.equals("menu") && replayGame) {
      menuButton(c,"Resume Replay",x+20,y+48,224,28,()->modal="",true);
      menuButton(c,"Statistics",x+20,y+90,224,28,this::openObserverStatistics159,true);
      menuButton(c,"Game Options",x+20,y+132,224,28,()->modal="options",true);
      menuButton(c,"Exit Replay",x+20,y+216,224,28,this::showReplays,true);
    } else if (modal.equals("menu")) {
      if(scrClient200!=null){
        boolean paused=NativeBridge.value(54,0)!=0;
        originalMenuButton(c,"gamemenu",1,paused?"Resume Game":"Pause Game",x,y,this::togglePcPause202,
            lastOutcome==0&&(paused||NativeBridge.value(55,0)>0));
        originalMenuButton(c,"gamemenu",2,"Message",x,y,()->{modal="";buttons.clear();openChat();},true);
      }else{
        originalMenuButton(c, "gamemenu", 1, null, x, y, () -> openSaves(true), lastOutcome == 0 && !defeatedObserver169() && (!multiplayerGame||nearby!=null&&nearby.host&&!nearby.closed));
        originalMenuButton(c, "gamemenu", 2, null, x, y, () -> openSaves(false), !multiplayerGame||nearby!=null&&nearby.host&&!nearby.closed);
      }
      originalMenuButton(c, "gamemenu", 3, null, x, y, () -> modal = "options", true);
      originalMenuButton(c, "gamemenu", 4, null, x, y, () -> {startupTips = false; modal = "tips";}, true);
      if (campaign != null) originalMenuButton(c, "gamemenu", 5, null, x, y, () -> modal = "objectives", true);
      originalMenuButton(c, "gamemenu", 6, localObserver159()||defeatedObserver169()?"Leave game":null, x, y, () -> modal = localObserver159()||defeatedObserver169()?"quit":"end", true);
      originalMenuButton(c, "gamemenu", 65533, scrClient200!=null?"Back":null, x, y, () -> modal = "", true);
    } else if (modal.equals("options")) {
      originalMenuButton(c, "options", 1, null, x, y, () -> modal = "speed", !multiplayerGame&&nearby==null&&!replayGame);
      originalMenuButton(c, "options", 2, null, x, y, () -> modal = "sound", true);
      originalMenuButton(c, "options", 3, null, x, y, () -> modal = "video", true);
      originalMenuButton(c, "options", 4, "Controls", x, y, () -> modal = "controls", true);
      menuButton(c, nearby==null?"Miscellaneous":"Network", x + 20, y + 172, 224, 28, () -> modal = nearby==null?"misc":"network", !spectating159());
      hud.menuSmall.draw(c, "Sound, speed and display preferences", x + 20, y + 215, 224, 1, 2, 0);
    } else if (modal.equals("end")) {
      originalMenuButton(c, "abrtmenu", 1, null, x, y, () -> modal = "restart", currentMission != null);
      originalMenuButton(c, "abrtmenu", 2, null, x, y, () -> modal = "quit", true);
      originalMenuButton(c, "abrtmenu", 3, null, x, y, () -> modal = "exit", true);
    } else if (modal.equals("sound")) {
      drawSoundSettings(c, x, y);
    } else if (modal.equals("speed")) {
      drawSpeedOptions136(c, x, y);
    } else if (modal.equals("video")) {
      hud.menuSmall.draw(c, "Renderer", x + 26, y + 38, 92, 0, 2, 0);
      radio(c, "CPU", rendererMode == RendererSettings.CPU, x + 130, y + 38, 92, () -> setRendererMode(RendererSettings.CPU));
      radio(c, "GPU", rendererMode == RendererSettings.GPU, x + 242, y + 38, 92, () -> setRendererMode(RendererSettings.GPU));
      hud.menuSmall.draw(c, "Widescreen", x + 26, y + 70, 320, 0, 2, 0);
      radio(c, "Off", !wide, x + 26, y + 88, 62, () -> setWideMode(0));
      radio(c, "On", wide && !overCamera, x + 98, y + 88, 62, () -> setWideMode(1));
      radio(c, "+ over camera area", wide && overCamera, x + 170, y + 88, 176, () -> setWideMode(2));
      uiLine(c, "Minimum zoom", hud.menuSmall, x + 26, y + 120, 154, 28, 1, 2);
      uiLine(c, "Maximum zoom", hud.menuSmall, x + 192, y + 120, 154, 28, 1, 2);
      option(c, zoomRange.minimumPercent + "%", x + 26, y + 151, 154,
          () -> setZoomRange(zoomRange.nextMinimum()));
      option(c, zoomRange.maximumPercent + "%", x + 192, y + 151, 154,
          () -> setZoomRange(zoomRange.nextMaximum()));
      option(c, "Frame rate: " + fps, x + 26, y + 182, 320, () -> {fps = fps == 30 ? 60 : fps == 60 ? 90 : fps == 90 ? 120 : 30; saveSettings();});
      toggle(c, "Smooth graphics (game + UI)", smoothGraphics, x + 26, y + 214, () -> {smoothGraphics = !smoothGraphics; NativeArt.setSmoothGraphics(smoothGraphics); saveSettings();});
      if (!preparedHd2Directory.isEmpty() && NativeBridge.value(41, 0) == 0) toggle(c, "Show SD/HD switch", showGraphicsSwitch, x + 26, y + 244, () -> {if (preparedHd2Directory.isEmpty() || NativeBridge.value(41, 0) != 0) return; showGraphicsSwitch = !showGraphicsSwitch; saveSettings();});
      toggle(c, "Enhanced lighting & effects", enhancedEffects, x + 26, y + 274, () -> {enhancedEffects = !enhancedEffects; NativeBridge.setRemasteredEffects(enhancedEffects); saveSettings();});
      if (wide) toggle(c, "Large unit group icons", largeGroupIcons, x + 26, y + 304, () -> {if (!wide) return; largeGroupIcons = !largeGroupIcons; saveSettings();});
      navigationOption(c, "Interface sizes", x + 26, y + 336, 320, () -> modal = "ui-sizes");
      toggle(c, "Show FPS", showFpsOverlay161, x + 26, y + 368, 130,
          () -> setFpsOverlayEnabled161(!showFpsOverlay161));
      if(remasteredGraphics() && rendererMode==RendererSettings.GPU && enhancedEffects)
        toggle(c,"HD bloom",hdBloom204,x+190,y+368,145,()->{
          hdBloom204=!hdBloom204;
          NativeBridge.setRemasteredBloom204(hdBloom204);
          saveSettings();
        });
      boolean lines = prefs.getBoolean(ORDER_LINES, false);
      toggle(c, "Show order & rally lines", lines, x + 26, y + 401, () -> setOrderLines(!prefs.getBoolean(ORDER_LINES, false)));
    } else if (modal.equals("network")) {
      toggle(c,"Show network overlay",networkStats,x+26,y+48,()->{networkStats=!networkStats;saveSettings();});
      body(c,(nearby==null?"No active match":nearby.summary())+"\n"+String.format(Locale.ROOT,"Display: %.1f FPS\nDrawing: %.2f ms/frame\nTotal frame work: %.2f ms/frame",displayFps,drawMs,frameMs)+"\nInput buffer: "+(nearby==null?168:nearby.frameMs()*4L)+" ms.\nWait: blocked on other devices.\nValues retain the last active sample.",x+26,y+88,320,142);
      navigationOption(c,"View / copy diagnostics",x+26,y+240,320,()->activity.runOnUiThread(activity::requestDiagnostics));
    } else if (modal.equals("ui-sizes")) {
      option(c, "Resources: " + resourcePercent + "%", x + 26, y + 44, 320, () -> {resourcePercent = resourcePercent >= 150 ? 100 : resourcePercent + 25; saveSettings();});
      option(c, "Command buttons: " + commandPercent + "%", x + 26, y + 85, 320, () -> {commandPercent = commandPercent >= 120 ? 100 : commandPercent + 10; saveSettings();});
      option(c, "Control groups: " + groupPercent + "%", x + 26, y + 126, 320, () -> {groupPercent = groupPercent >= 150 ? 75 : Math.min(150, groupPercent + 25); saveSettings();});
      option(c, "Descriptions & messages: " + descriptionPercent + "%", x + 26, y + 167, 320, () -> {descriptionPercent = descriptionPercent >= 150 ? 100 : descriptionPercent + 25; saveSettings();});
      option(c, "Selection & move buttons: " + touchPercent + "%", x + 26, y + 208, 320, () -> {touchPercent = touchPercent >= 150 ? 100 : touchPercent + 25; saveSettings();});
      option(c, "Reset interface sizes", x + 26, y + 249, 320, () -> {resourcePercent = commandPercent = groupPercent = descriptionPercent = touchPercent = 100; saveSettings();});
    } else if (modal.equals("misc")) {
      toggle(c, "Nearby enemies defend their base", nearbyDefenders, x + 22, y + 52, () -> {
        nearbyDefenders = !nearbyDefenders; syncControls(); saveSettings();
      });
      int difficulty = NativeBridge.value(75, 0);
      if (difficulty >= 0) {
        body(c, "Attacked bases call nearby idle combat units to help.", x + 22, y + 87, 324, 42);
        toggle(c, "Hard campaign AI", difficulty == 1, x + 22, y + 132, () -> {
          int current = NativeBridge.value(75, 0);
          if (current < 0) return;
          boolean enabled = current == 0;
          NativeBridge.command(52, enabled ? 1 : 0, 0, 0, 0);
          prefs.edit().putBoolean("hard-campaign-ai", enabled).apply();
        });
        body(c, "Enemy bases send extra attack waves. Nearby defenders respond faster when enabled.", x + 22, y + 168, 324, 44);
      } else {
        body(c, "When enabled, attacked bases call nearby idle combat units to help.\n\nScripted mission attacks still run.", x + 22, y + 93, 324, 100);
      }
      if(scrClient200==null)navigationOption(c, "Cheats", x + 22, y + (difficulty >= 0 ? 217 : 190), 324, () -> modal = "testing");
    } else if (modal.equals("testing")) {
      if(canRadio223())toggle(c,"Radio Free Zerg",radioFreeZerg223,x+26,y+274,this::toggleRadio223);
      option(c, "+10,000 minerals and gas", x + 26, y + 46, 320, () -> NativeBridge.command(9, 0, 0, 0, 0));
      toggle(c, "Instant production", instant, x + 26, y + 84, () -> {instant = !instant; NativeBridge.command(10, instant ? 1 : 0, 0, 0, 0);});
      option(c, "Reveal map", x + 26, y + 116, 320, () -> NativeBridge.command(11, 0, 0, 0, 0));
      navigationOption(c, "Force victory (end match)", x + 26, y + 158, 320, () -> {NativeBridge.command(13, 1, 0, 0, 0); modal = "";});
      toggle(c,"Invincibility",NativeBridge.value(22,0)!=0,x+26,y+200,
          ()->NativeBridge.command(29,NativeBridge.value(22,0)==0?1:0,0,0,0));
      toggle(c,"Unlimited supply (200)",NativeBridge.value(24,0)!=0,x+26,y+238,
          ()->NativeBridge.command(30,NativeBridge.value(24,0)==0?1:0,0,0,0));
    } else if (modal.equals("controls") || modal.startsWith("control-")) {
      drawControls(c, x, y);
    } else if (modal.equals("objectives")) {
      if (campaign != null) body(c, campaign.objectives, x + 26, y + 47, 320, 232);
    } else {
      final String action = modal;
      body(c, "Current progress will be lost.\nContinue?", x + 20, y + 55, 224, 95);
      menuButton(c, "Confirm", x + 20, y + 180, 224, 28, () -> {
        if (action.equals("restart")) loadMission152(currentMission,campaignProfile,true);
        else if (action.equals("exit")) {closeNearby();activity.runOnUiThread(activity::requestExit);}
        else showMain();
      }, true);
      menuButton(c, "Cancel", x + 20, y + 220, 224, 28, () -> modal = localObserver159()?"menu":"end", true);
      return true;
    }
    if (!modal.equals("menu")) menuButton(c, "Previous", left + (sheet ? 72 : 20), y + (modal.equals("video") ? 438 : modal.equals("sound") ? 380 : modal.equals("testing") && canRadio223() ? 330 : sheet ? 290 : 252), 224, 28, this::modalBack, true);
    return true;
  }

  private void drawSpeedOptions136(Canvas c, float x, float y) {
    double[] values = {167, 111, 83, 67, 56, 48, 42, 21, 10.5, 5.25, 2.625};
    String[] labels = {"Slowest", "Slower", "Slow", "Normal", "Fast", "Faster", "Fastest (1x)", "2x Fastest", "4x Fastest", "8x Fastest", "16x Fastest"};
    for (int i = 0; i < values.length; i++) {
      final double value = values[i];
      radio(c, labels[i], speed == value, x + 22 + (i % 2) * 165,
          y + 48 + (i / 2) * 34, 158, () -> {speed = value; accumulator = 0; saveSettings();rememberGameSpeed161(value);});
    }
    hud.menuSmall.draw(c, "Actual speed depends on your device.", x + 24, y + 260, 320, 1, 2, 0);
  }

  private boolean drawControlGuides136(Canvas c) {
    boolean index=modal.equals("control-guides");
    if(!index&&!modal.startsWith("control-guide-"))return false;
    int width=index?368:604,height=index?330:432;
    float x=(logicalWidth-width)/2f,y=index?32:24;
    panel(c,x,y,width,height);
    String title=index?"Controls guides":modal.equals("control-guide-gamepad")?"Gamepad guide":
        modal.equals("control-guide-desktop")?"Mouse/keyboard guide":"Touch guide";
    text(c,title,x+12,y+10,width-24,1,2);
    if(index) {
      navigationOption(c,"Gamepad guide",x+22,y+56,324,()->modal="control-guide-gamepad");
      navigationOption(c,"Mouse/keyboard guide",x+22,y+136,324,()->modal="control-guide-desktop");
      navigationOption(c,"Touch guide",x+22,y+216,324,()->modal="control-guide-touch");
    } else if(modal.equals("control-guide-desktop")) {
      drawDesktopGuide(c,x+22,y+56);
    } else if(modal.equals("control-guide-gamepad")) {
      body(c,GamepadSettings.POINTER_GUIDE,x+22,y+50,560,78);
      body(c,GamepadSettings.MENU_GUIDE,x+22,y+132,560,78);
      body(c,"Optional selection and commands",x+22,y+218,560,28);
      body(c,GamepadSettings.SELECTION_GUIDE,x+22,y+250,560,60);
      body(c,GamepadSettings.WHEEL_GUIDE,x+22,y+316,560,70);
    } else {
      body(c, "Tap a friendly unit to select it.\n"
          + (controls.doubleTap ? "Double tap to select its type.\n" : "Double tap selection is off.\n")
          + (controls.groundOrders ? "Army ground taps: " + (controls.attackTap ? "attack move.\n" : "move.\n") : "Ground-tap orders are off. Use command buttons.\n")
          + "Workers move, gather and build.\n"
          + (controls.dragMode == 1 ? "Drag to select; use two fingers to pan.\n" : "Drag to pan; hold, then drag to select.\n")
          + (zoomRange.canZoom() && controls.pinchZoom ? "Pinch with two fingers to zoom.\n" : "Pinch zoom is off.\n")
          + "Tap or drag the minimap to move the camera.\n"
          + (controls.confirmBuild ? "Position a building, then tap Build.\n" : "Release your finger to place a building.\n")
          + (controls.tooltips ? "Hold a command to read its details.\n" : "Command descriptions are off.\n")
          + (controls.controlGroups ? "Groups: tap empty to assign; hold for half a second to replace; tap recalls; double tap centers.\n" : "")
          + "Tap a production icon to cancel it.\nBack cancels targeting or opens this menu.", x + 22, y + 52, 560, 302);

    }
    menuButton(c,"Previous",x+(width-224)/2f,y+height-40,224,28,this::modalBack,true);
    return true;
  }

  private boolean controlGuideBack136() {
    if(modal.startsWith("control-guide-")) {modal="control-guides";return true;}
    if(modal.equals("control-guides")) {modal="controls";return true;}
    return false;
  }

  private void modalBack() {
    if(modal.equals("observer-stats159")||modal.equals("local-race159")){modal="";return;}
    if(modal.equals("campaign-advisory153")){answerCampaign153(false);return;}
    if(modal.equals("map-error")){closeMapError161();return;}
    if(modal.equals("diplomacy151")){diplomacy151=null;modal="";return;}
    if(modal.equals("map-delete113")){mapDelete113=null;modal="map-options113";buttons.clear();return;}
    if(modal.equals("map-options113")){closeMapOptions113();return;}
    if(modal.equals("match-options")){closeMatchOptions113();return;}
    if(modal.equals("eud-options")||modal.equals("map-text-language")){closeEudOptions107();return;}
    if(modal.equals("lobby-colors")){closeLobbyColors();return;}
    if(modal.equals("map-import")){closeMapImport();return;}
    if(modal.equals("eud-keys")){modal="";return;}
    if(modal.equals("map-details")){closeMapDetails();return;}
    if(modal.equals("control-desktop")){desktopSettingsBack();return;}
    if(modal.equals("replay-options162")){closeReplayOptions162();return;}
    if(modal.equals("replay-delete")&&page.equals("replays")){openReplayOptions162();return;}
    if (modal.equals("replay-delete")||modal.equals("replay-notice")) {modal="";return;}
    if (modal.startsWith("gamepad")) { gamepadSettingsBack(); return; }
    if (controlGuideBack136()) return;
    if (modal.equals("control-timing")) { modal = "control-select"; return; }
    if(modal.equals("nearby-error")){showMain();return;}
    if (modal.equals("save") || modal.equals("load")) {modal=activeGame&&page.equals("game")?"menu":"";return;}
    if (modal.startsWith("save-")) {modal=saveMode;return;}
    if (modal.equals("outcome")) {showResults(); return;}
    if (modal.equals("tips")) {modal = startupTips ? "" : "menu"; startupTips = false;}
    else if (modal.startsWith("control-")) modal = "controls";
    else if (modal.equals("ui-sizes")) modal = "video";
    else if (modal.equals("testing")) modal = "misc";
    else if (Arrays.asList("sound", "speed", "video", "network", "misc", "controls").contains(modal)) modal = "options";
    else if (Arrays.asList("quit", "restart", "exit").contains(modal)) modal = "end";
    else if (Arrays.asList("options", "end", "controls", "objectives").contains(modal)) modal = "menu";
    else modal = "";
  }

  private void changeControls(Runnable update) {
    update.run(); controls.preset = "Custom"; applyControls();
  }

  /** Controller settings are available only through the in-game Controls menu. */
  void openGamepadSettings() {
    enqueue(() -> {
      if (!activeGame || !page.equals("game") || modal.startsWith("gamepad")) return;
      resetGamepad();
      cancelGesture();
      gamepad.load(prefs);
      gamepadReturnModal = modal;
      modal = "gamepad";
    });
  }

  private void gamepadSettingsBack() {
    resetGamepad();
    if (modal.equals("gamepad-action")) modal = "gamepad-bindings";
    else if (!modal.equals("gamepad")) modal = "gamepad";
    else {
      modal = gamepadReturnModal;
      gamepadReturnModal = "";
    }
  }

  private void changeGamepad(Runnable update) {
    // Cancel any held controller input before a binding or enable state changes.
    resetGamepad();
    update.run();
    boolean hasCenterLock=false;
    for(int binding:gamepad.bindings)if(binding==GamepadControls.CENTER_LOCK)hasCenterLock=true;
    if(!hasCenterLock)padOverlay.centered=false;
    gamepad.save(prefs);
  }

  private void gamepadLine(Canvas c, String label, float x, float y, int width,
      int height, int align, int color) {
    NativeArt.Font f = hud != null && page.equals("game") ? hud.menuSmall
        : glue != null ? glue.small : null;
    if (f != null) uiLine(c, label, f, x, y, width, height, align, color);
    else {
      c.save(); c.clipRect(x, y, x + width, y + height);
      fallbackMenu(c,label,x,y,width,height,color);
      c.restore();
    }
  }

  private void gamepadOption(Canvas c, String label, String detail, float x, float y,
      int width, int height, boolean selected, Runnable action) {
    gamepadOption(c,label,detail,x,y,width,height,selected,action,true);
  }

  private void gamepadChoice(Canvas c, String label, String detail, float x, float y,
      int width, int height, boolean selected, Runnable action) {
    gamepadOption(c,label,detail,x,y,width,height,selected,action,false);
  }

  private void gamepadOption(Canvas c, String label, String detail, float x, float y,
      int width, int height, boolean selected, Runnable action, boolean navigation) {
    if (page.equals("game") && hud != null)
      RemasteredArt.draw(c, hud.panel(width, height, true, true), x, y, NativeArt.PIXELS);
    else if (glue != null) RemasteredArt.draw(c, glue.panel(width, height, true), x, y, NativeArt.PIXELS);
    else panel(c, x, y, width, height);
    boolean hot = pressed != null && pressed.rect.contains(x + width / 2f, y + height / 2f);
    int color = hot ? 4 : selected ? 7 : 2;
    if (detail != null) {
      gamepadLine(c, detail, x + 8, y + 20, width - 16, height - 22, 1, color);
    }
    queueMenuButton(new RectF(x,y,x+width,y+height),action,true,label,navigation,
        shown->gamepadLine(c,shown,x+8,detail==null?y:y+2,width-16,detail==null?height:18,1,detail==null?color:2));
  }

  private void gamepadToggle(Canvas c, String label, boolean on, float x, float y,
      Runnable action) {
    paint.setColor(0xff040e26); c.drawRect(x, y + 5, x + 14, y + 19, paint);
    paint.setStyle(Paint.Style.STROKE);
    paint.setColor(on ? 0xffd1be56 : 0xff6282bc);
    c.drawRect(x, y + 5, x + 14, y + 19, paint);
    if (on) {
      paint.setStrokeWidth(2);
      c.drawLine(x + 2, y + 12, x + 6, y + 16, paint);
      c.drawLine(x + 6, y + 16, x + 12, y + 8, paint);
      paint.setStrokeWidth(1);
    }
    paint.setStyle(Paint.Style.FILL);
    gamepadLine(c, label, x + 24, y, 368, 26, 0, 2);
    add(new RectF(x - 4, y - 3, x + 396, y + 29), action, true);
  }

  private void gamepadSlider(Canvas c, String label, int value, int min, int max,
      float x, float y, java.util.function.Consumer<Integer> setter) {
    gamepadLine(c, PortText.text(label) + ": " + value + "%", x, y, 198, 28, 0, 2);
    float left = x + 208, width = 184, fraction = (value - min) / (float)(max - min);
    paint.setColor(0xff52698d); c.drawRect(left - 1, y + 10, left + width + 1, y + 17, paint);
    paint.setColor(0xff040e26); c.drawRect(left, y + 11, left + width, y + 16, paint);
    paint.setColor(0xff91aedc); c.drawRect(left, y + 11, left + width * fraction, y + 16, paint);
    float knob = left + width * fraction;
    paint.setColor(0xffd1be56); c.drawRect(knob - 5, y + 6, knob + 5, y + 22, paint);
    paint.setColor(0xff182749); c.drawRect(knob - 2, y + 8, knob + 2, y + 20, paint);
    Button b = new Button(new RectF(left, y - 4, left + width, y + 32), () -> {}, true);
    b.slider = v -> setter.accept(GamepadSettings.sliderPercent(v, min, max));
    buttons.add(b);
  }

  private boolean drawGamepadSettings(Canvas c) {
    if(drawDesktopSettings(c))return true;
    if (!modal.startsWith("gamepad")) return false;
    float x = (logicalWidth - 440) / 2f, y = 40;
    dimBackground134(c, 0x80000000);
    panel(c, x, y, 440, 400);
    String title = modal.equals("gamepad-bindings") ? "Button assignments"
        : modal.equals("gamepad-action") ? GamepadControls.BUTTON_LABELS[gamepadBinding]
        : modal.equals("gamepad-reset") ? "Reset to defaults" : "Gamepad controls";
    text(c, title, x + 12, y + 12, 416, 1, 2);
    if (modal.equals("gamepad")) {
      gamepadToggle(c, "Enable gamepad", gamepad.enabled, x + 24, y + 38,
          () -> changeGamepad(() -> gamepad.enabled = !gamepad.enabled));
      gamepadToggle(c, "Swap pointer and camera sticks", gamepad.swapSticks, x + 24, y + 74,
          () -> changeGamepad(() -> gamepad.swapSticks = !gamepad.swapSticks));
      gamepadToggle(c, "Hold to expand selection", gamepad.expandingSelection, x + 24, y + 110,
          () -> changeGamepad(() -> gamepad.expandingSelection = !gamepad.expandingSelection));
      gamepadToggle(c, "D-pad unit selection", gamepad.dpadSelection, x + 24, y + 146,
          () -> changeGamepad(() -> gamepad.dpadSelection = !gamepad.dpadSelection));
      gamepadSlider(c, "Pointer speed", Math.round(gamepad.pointerSpeed * 100), 25, 300, x + 24, y + 183,
          value -> { gamepad.pointerSpeed = value / 100f; gamepad.save(prefs); });
      gamepadSlider(c, "Camera speed", Math.round(gamepad.cameraSpeed * 100), 25, 300, x + 24, y + 221,
          value -> { gamepad.cameraSpeed = value / 100f; gamepad.save(prefs); });
      gamepadSlider(c, "Stick dead zone", Math.round(gamepad.deadZone * 100), 5, 50, x + 24, y + 259,
          value -> { gamepad.deadZone = value / 100f; gamepad.save(prefs); });
      gamepadOption(c, "Button assignments", null, x + 24, y + 300, 192, 32, false,
          () -> modal = "gamepad-bindings");
      gamepadOption(c, "Reset to defaults", null, x + 224, y + 300, 192, 32, false,
          () -> modal = "gamepad-reset");
    } else if (modal.equals("gamepad-bindings")) {
      for (int i = 0; i < GamepadControls.BUTTONS.length; i++) {
        final int binding = i;
        gamepadOption(c, GamepadControls.BUTTON_LABELS[i], GamepadControls.ACTION_LABELS[gamepad.bindings[i]],
            x + 24 + (i % 2) * 200, y + 46 + (i / 2) * 46, 192, 42, false,
            () -> { gamepadBinding = binding; modal = "gamepad-action"; });
      }
    } else if (modal.equals("gamepad-action")) {
      for (int i = 0; i < GamepadControls.ACTION_LABELS.length; i++) {
        final int action = i;
        gamepadChoice(c, GamepadControls.ACTION_LABELS[i], null,
            x + 24 + (i % 2) * 200, y + 46 + (i / 2) * 33, 192, 30,
            gamepad.bindings[gamepadBinding] == action,
            () -> { changeGamepad(() -> gamepad.bindings[gamepadBinding] = action); modal = "gamepad-bindings"; });
      }
    } else if (modal.equals("gamepad-reset")) {
      body(c, "Reset all gamepad controls to their defaults?", x + 24, y + 75, 392, 120);
      gamepadOption(c, "Reset to defaults", null, x + 24, y + 238, 192, 32, false,
          () -> { changeGamepad(gamepad::reset); modal = "gamepad"; });
      gamepadOption(c, "Cancel", null, x + 224, y + 238, 192, 32, false, this::gamepadSettingsBack);
      return true;
    }
    gamepadOption(c, "Previous", null, x + 112, y + 350, 216, 32, false, this::gamepadSettingsBack);
    return true;
  }

  private void applyControls() {
    controls.save(prefs);
    syncControls();
  }

  private void syncControls() {
    commandHover.holdMs = controls.tooltipMs;
    commandHover.enabled = controls.tooltips;
    applyOrderLines();
    NativeBridge.command(22, controls.radius, controls.attackTap ? 1 : 0, controls.groundOrders ? 1 : 0, 0);
    NativeBridge.command(23, nearbyDefenders ? 1 : 0, 0, 0, 0);
    NativeBridge.command(26, 1, 0, 0, 0); // This host owns timed edge scrolling.
    // Larva behavior belongs to immutable custom/multiplayer Match Options.
    if (controls.selectionButton == 0) oneShotSelect = false;
  }

  private void controlOption(Canvas c, String label, float x, float y, Runnable update) {
    option(c, label, x + 22, y, 324, () -> changeControls(update));
  }

  private void drawControls(Canvas c, float x, float y) {
    if (modal.equals("controls")) {
      navigationOption(c, "Selection settings", x + 22, y + 48, 324, () -> modal = "control-select");
      navigationOption(c, "Camera settings", x + 22, y + 88, 324, () -> modal = "control-camera");
      navigationOption(c, "Command settings", x + 22, y + 128, 324, () -> modal = "control-orders");
      navigationOption(c,"Gamepad controls",x+22,y+168,324,this::openGamepadSettings);
      navigationOption(c,"Mouse & keyboard",x+22,y+208,324,this::openDesktopSettings);
      navigationOption(c, "Controls guides", x + 22, y + 248, 324, () -> modal = "control-guides");
    } else if (modal.equals("control-select")) {
      toggle(c, "Hold tap always selects", controls.holdSelect, x + 22, y + 44, () -> changeControls(() -> controls.holdSelect = !controls.holdSelect));
      toggle(c, "Double tap selects same type", controls.doubleTap, x + 22, y + 78, () -> changeControls(() -> controls.doubleTap = !controls.doubleTap));
      controlOption(c, "Selection button: " + new String[]{"Off", "Left", "Right"}[controls.selectionButton], x, y + 112, () -> controls.selectionButton = (controls.selectionButton + 1) % 3);
      toggle(c, "Show control group buttons", controls.controlGroups, x + 22, y + 146, () -> changeControls(() -> controls.controlGroups = !controls.controlGroups));
      toggle(c, "Lower selection button", controls.lowerSelectionButton149, x + 22, y + 180,
          () -> changeControls(() -> controls.lowerSelectionButton149 = !controls.lowerSelectionButton149));
      boolean margins=sideControlsAvailable192();
      if(margins)toggle(c,"Touch buttons in side margins",controls.sideMargins192,x+22,y+214,
          ()->changeControls(()->controls.sideMargins192=!controls.sideMargins192));
      navigationOption(c, "Timing & accuracy", x + 22, y + (margins?248:214), 324, () -> modal = "control-timing");
    } else if (modal.equals("control-timing")) {
      controlOption(c, "Drag: " + (controls.dragMode == 0 ? "Pan / hold to select" : "Select / two fingers pan"), x, y + 45, () -> controls.dragMode = 1 - controls.dragMode);
      controlOption(c, "Selection hold: " + controls.holdMs + " ms", x, y + 76, () -> controls.holdMs = controls.holdMs >= 500 ? 100 : controls.holdMs + 50);
      controlOption(c, "Tap tolerance: " + (controls.radius == 0 ? "Exact" : controls.radius), x, y + 107, () -> controls.radius = controls.radius >= 40 ? 0 : Math.min(40, controls.radius + 4));
      controlOption(c, "Double tap window: " + controls.doubleTapMs + " ms", x, y + 138, () -> controls.doubleTapMs = controls.doubleTapMs >= 500 ? 200 : controls.doubleTapMs + 50);
    } else if (modal.equals("control-camera")) {
      controlOption(c, "Pan speed: " + Math.round(controls.panSpeed * 100) + "%", x, y + 40, () -> controls.panSpeed = controls.panSpeed >= 2.5f ? .5f : controls.panSpeed + .25f);
      controlOption(c, "Pinch sensitivity: " + Math.round(controls.pinchSpeed * 100) + "%", x, y + 72, () -> controls.pinchSpeed = controls.pinchSpeed >= 2.5f ? .5f : controls.pinchSpeed + .25f);
      toggle(c, "Pinch zoom", controls.pinchZoom, x + 22, y + 104, () -> changeControls(() -> controls.pinchZoom = !controls.pinchZoom));
      body(c, "Two fingers always pan, even with zoom off.", x + 22, y + 132, 324, 30);
      toggle(c, "Reverse camera drag", controls.reversePan, x + 22, y + 168, () -> changeControls(() -> controls.reversePan = !controls.reversePan));
      toggle(c, "Scroll while placing", controls.placementScroll, x + 22, y + 198, () -> changeControls(() -> controls.placementScroll = !controls.placementScroll));
      toggle(c, "Minimap hold issues orders", controls.minimapOrders, x + 22, y + 228, () -> changeControls(() -> controls.minimapOrders = !controls.minimapOrders));
      controlOption(c, "Minimap order hold: " + controls.miniHoldMs + " ms", x, y + 258, () -> controls.miniHoldMs = controls.miniHoldMs >= 800 ? 250 : controls.miniHoldMs + 50);
    } else if (modal.equals("control-orders")) {
      toggle(c, "Disable ground-tap orders", !controls.groundOrders, x + 22, y + 40, () -> changeControls(() -> controls.groundOrders = !controls.groundOrders));
      controlOption(c, "Enabled army taps: " + (controls.attackTap ? "Attack move" : "Move"), x, y + 72, () -> controls.attackTap = !controls.attackTap);
      toggle(c, "Hover and hold descriptions", controls.tooltips, x + 22, y + 104, () -> changeControls(() -> controls.tooltips = !controls.tooltips));
      controlOption(c, "Description hold: " + controls.tooltipMs + " ms", x, y + 136, () -> controls.tooltipMs = controls.tooltipMs >= 800 ? 150 : controls.tooltipMs + 50);
      toggle(c, "Confirm building placement", controls.confirmBuild, x + 22, y + 168, () -> changeControls(() -> controls.confirmBuild = !controls.confirmBuild));
      toggle(c, "Build buttons follow placement", controls.placementButtonsFollow, x + 22, y + 200, () -> changeControls(() -> controls.placementButtonsFollow = !controls.placementButtonsFollow));
      controlOption(c, "Building finger offset: " + controls.placementOffset, x, y + 232, () -> controls.placementOffset = controls.placementOffset >= 96 ? 0 : controls.placementOffset + 16);
      toggle(c, "Show attack / move toggle", controls.commandModeButton, x + 22, y + 264, () -> changeControls(() -> controls.commandModeButton = !controls.commandModeButton));
    }
  }

  private String tipText() {
    // Tips are app interface content. An imported tips.tbl may have a different
    // language from both the selected interface and the core game archives.
    // Translate the stable key now so a language change cannot leave stale text.
    return PortText.text(tips[Math.floorMod(tipIndex, tips.length)]);
  }

  private float briefScrollLimit(NativeArt.Widget box) {
    int height = glue.dialogue.lines(campaign.message, box.w).size() * 19;
    return Math.max(0, height - box.h);
  }

  private void loadAudioSettings() {
    showSubtitles = prefs.getBoolean("show-subtitles", true);
    NativeBridge.command(55, showSubtitles ? 1 : 0, 0, 0, 0);
    muted = prefs.getBoolean("muted", false);
    soundFlags223=prefs.getInt("sound-flags223",7)&7;
    effects = prefs.getFloat("effects", .5f);
    music = prefs.getFloat("music", .25f);
    // Preserve the old off setting as zero volume once. After migration, raising
    // the slider must work without an invisible switch turning music off again.
    if (prefs.contains("music-enabled")) {
      if (!prefs.getBoolean("music-enabled", true)) music = 0;
      prefs.edit().putFloat("music", music).remove("music-enabled").apply();
    }
  }

  private void saveSettings() {
    syncAudio();
    prefs
        .edit()
        .putInt("fps", fps)
        .putInt("resource-percent", resourcePercent)
        .putInt("command-percent", commandPercent)
        .putInt("group-percent", groupPercent)
        .putBoolean("large-group-icons", largeGroupIcons)
        .putBoolean("show-graphics-switch", showGraphicsSwitch)
        .putBoolean("hd-emissive-bloom",hdBloom204)
        .putBoolean("remastered-effects", enhancedEffects)
        .putBoolean("smooth-graphics", smoothGraphics)
        .putInt("description-percent", descriptionPercent)
        .putInt("touch-percent", touchPercent)
        .putFloat("frame-ms", (float) speed)
        .putBoolean("muted", muted)
        .putBoolean("show-subtitles", showSubtitles)
        .remove("music-enabled")
        .putBoolean("nearby-defenders", nearbyDefenders)
        .putBoolean("network-stats", networkStats)
        .remove("music-track")
        .putFloat("music", music)
        .putInt("sound-flags223",soundFlags223)
        .putFloat("effects", effects)
        .putFloat("zoom", zoom)
        .putBoolean("wide", wide)
        .putBoolean("wide-over-camera", overCamera)
        .putInt(ZoomPolicy196.MIN_KEY, zoomRange.minimumPercent)
        .putInt(ZoomPolicy196.MAX_KEY, zoomRange.maximumPercent)
        .remove("allow-zoom")
        .remove("zoom-out")
        .apply();
  }

  private void resizeWorld() {
    resizeWorld(false);
  }

  private void resizeWorld(boolean keepDrag) {
    // A pinch can resize the viewport dozens of times. Keep partial map pixels
    // between those resizes so a slow gesture travels as far as a fast one.
    if (keepDrag) cameraPan.stopEdge();
    else cameraPan.reset();
    eudDesktopScroll102.reset();eudTouchScroll102.reset();eudPadScroll102.reset();
    logicalWidth =
        wide
            ? Math.max(
                640, Math.min(1600, Math.round(physicalWidth * 480f / Math.max(1, physicalHeight))))
            : 640;
    int w = Math.max(160, Math.round(logicalWidth / zoom)),
        h = Math.max(160, Math.round(480 / zoom));
    NativeBridge.resize(w, h, zoom);
    syncControls();
    NativeBridge.command(21, Math.round((480 - NativeHud.WORLD_BOTTOM) / zoom), 0, 0, 0);
    worldWidth = w;
    worldHeight = h;
    allocateWorldBitmap();
    if (placement || interruptedPlacement136) parkWorldPointer137();
  }

  private void zoomAt(float next, float anchorX, float anchorY, double dx, double dy) {
    dx += CameraPan.zoomDelta(anchorX, zoom, next);
    dy += CameraPan.zoomDelta(anchorY, zoom, next);
    // Both resize and pan clamp the camera. Pan with the smaller viewport,
    // or zooming out at the right/bottom edge moves the camera twice.
    boolean zoomingOut = next < zoom;
    if (zoomingOut) panCamera(dx, dy);
    zoom = next;
    resizeWorld(true);
    if (!zoomingOut) panCamera(dx, dy);
  }

  private void allocateWorldBitmap() {
    boolean hd = activeHd2Directory != null && !activeHd2Directory.isEmpty()
        && NativeBridge.value(41, 0) == 0;  // EUD maps use their original indexed graphics.
    float displayScale = Math.min(physicalWidth / (float) logicalWidth, physicalHeight / 480f);
    int displayWidth = Math.max(1, Math.round(logicalWidth * displayScale));
    int displayHeight = Math.max(1, Math.round(480 * displayScale));
    int scale = Hd2FrameSize.scale(hd, worldWidth, worldHeight, maxBitmapWidth, maxBitmapHeight,
        displayWidth, displayHeight);
    int w = worldWidth * scale, h = worldHeight * scale;
    if (world != null && world.getWidth() == w && world.getHeight() == h) return;
    if (scale == 2) {
      try {
        world = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888);
        return;
      } catch (OutOfMemoryError allocationFailed) {
        // Keep the same camera and touch mapping on memory-constrained phones.
        if (world != null && world.getWidth() == worldWidth && world.getHeight() == worldHeight) return;
      }
    }
    world = Bitmap.createBitmap(worldWidth, worldHeight, Bitmap.Config.ARGB_8888);
  }

  private void loadMission(JSONObject mission) {
    loadMission152(mission,campaignProgress.playerId(selectedProfile),false);
  }

  private void loadMission152(JSONObject mission,String owner,boolean continuation) {
    if(!requireCurrentImports160())return;
    if(mission==null)return;
    String profile=campaignProgress.playerName(owner);
    if(!continuation&&!campaignProgress.missionUnlocked(profile,mission.optString("id"))) {
      message("Complete the previous mission to unlock this mission.");return;
    }
    // A valid save/restart or authored continuation is already authorized. An
    // orphaned save keeps its empty owner instead of crediting the current ID.
    if(continuation&&campaignProgress.unlockScenario(owner,mission.optString("id")))saveCampaignProgress();
    try {
      closeBriefMovies();
      if (hud != null) {
        hud.close();
        hud = null;
      }
      closeGlue();
      currentMission = mission;
      campaignProfile = owner;
      missionCode = mission.getInt("code");
      missionRace = mission.getInt("race");
      expansion = mission.optString("game").equals("broodwar");
      String filename = CampaignData.filename(mission.getString("id"));
      GameLocales149.loadCampaign(gameFiles,missionCode,(source,rebuild)->{
        if(rebuild)NativeData.discard(archiveCache210,"mission");
        File mpq=NativeData.prepare(source,archiveCache210,"mission");
        campaignAudioBinding193=GameLocales149.stockAudioBinding(ProjectFiles.existing(gameFiles,filename),source);
        NativeBridge.open(3,mpq.getPath());
        NativeBridge.setCampaignAudioBinding193(campaignAudioBinding193);
        releaseSavedMap(); activeMapSource=mpq;
        prepareBattlefield204();
        NativeBridge.init(640,480,missionCode,missionRace);
        NativeBridge.command(52, prefs.getBoolean("hard-campaign-ai", false) ? 1 : 0, 0, 0, 0);
      });
      replayGame=false;multiplayerGame=false;multiplayerSaves=false;
      beginPlayerStatistics195(owner,PlayerStatistics195.CAMPAIGN);
      activeGame = true;
      resizeWorld();
      renderWorld132(world, 0, clock);
      hud = createHud(missionRace);
      campaign = campaignMissionDialogue219(mission.getInt("player"));
      lastOutcome = 0;
      nextScenario = "";
      errorSeq = -1;
      instant = false;
      music("briefing");
      loadStory(mission);
      if (remasteredStory == null && story.isEmpty()) showBriefing();
      else {
        page = "story";
        logicalWidth = 640;
        modal = "";
      }
    } catch (Exception e) {
      activeGame = false;
      error(e);
    }
  }

  private void showBriefing() {
    screen(
        "briefing",
        "glurdy" + new String[] {"z", "t", "p"}[missionRace],
        "palr" + new String[] {"z", "t", "p"}[missionRace],
        true);
    campaign.replay();
    lastBriefRevision = -1;
  }

  private void leaveBriefing() {
    if(nearby!=null&&nearby.briefing140){nearby.cancelBriefing140();return;}
    if(missionCode==0&&customSetup.useMapSettings) {
      closeBriefMovies();NativeBridge.endGame();activeGame=false;campaign=null;showCustom();
    }else showCampaign();
  }

  private void startBriefingMission140() {
    if(nearby!=null&&nearby.briefing140){
      nearby.finishBriefing140();NativeBridge.sound(null,62,false);return;
    }
    if(glue!=null)glue.selectedStart=true;
    navigate(this::startMission);
  }

  private boolean canSkipTutorial() {
    return campaign != null && campaign.skipTutorial && currentMission != null
        && missionCode > 0 && !multiplayerGame && !replayGame && nearby == null;
  }

  private void drawTutorialSkip(Canvas c) {
    if (!canSkipTutorial()) return;
    if (glue == null) {
      button(c,"Skip Tutorial",210,330,220,36,this::skipTutorial,true);
    } else {
      glue.drawTutorialButton(c);
      glueButton(c,19,null,this::skipTutorial);
    }
  }

  private void skipTutorial() {
    if (!canSkipTutorial()) return;
    JSONObject next=nextCampaignMission152();
    if (next==null || !installed(next)) { message("Import the next campaign mission to continue."); return; }
    NativeBridge.sound(null,62,false);
    navigate(() -> loadMission152(next,campaignProfile,true));
  }

  private void cancelBriefingMission140() {
    if(nearby!=null&&nearby.briefing140)leaveBriefing();
    else navigate(this::leaveBriefing);
  }

  private void startMission() {
    if(!requireCurrentImports160())return;
    refreshEudInput95();
    closeBriefMovies();
    closeGlue();
    if (campaign != null) campaign.enterMission();
    hint = "";
    if (hud != null) {hud.transmissionType = -1; hud.transmissionTalk = false;}
    page = "game";
    // Multiplayer resume enters from the lobby after restoring ordered input.
    // Every client records its own now-closed editor once the game page exists.
    if(eudChatGame101())NativeBridge.command(42,0,0,0,0);
    startupTips = !multiplayerGame && nearby==null && prefs.getBoolean("show-tips", true);
    modal = startupTips ? "tips" : "";
    resizeWorld();
    NativeBridge.sound(null, 62, false);
    music("game");
    accumulator = 0;
    lastTime = 0;
    recordCampaignStarted156();
  }

  private void drawBriefing(Canvas c) {
    boolean waiting=nearby!=null&&nearby.briefing140&&nearby.briefingReady140;
    if (glue == null) {
      text(c, campaign.message, 30, 100, 580, 0, 2);
      button(c, waiting?"Ready":"Start Mission", 210, 380, 220, 40, this::startBriefingMission140, !waiting);
      return;
    }
    NativeArt.Widget textBox = glue.layout.get(65526), goals = glue.layout.get(65525);
    if (campaign.messageRevision != lastBriefRevision) {
      lastBriefRevision = campaign.messageRevision;
      transmissionStart = clock;
      transmissionLength = campaign.messageDuration;
      briefManual = -1;
      briefScroll = 0;
    }
    if (textBox != null) {
      c.save();
      c.translate(glue.shift(textBox), 0);
      c.clipRect(textBox.rect());
      List<String> lines = glue.dialogue.lines(campaign.message, textBox.w);
      double position = campaign.transmission ? campaign.transmissionPosition : clock - transmissionStart;
      double speech = transmissionLength;
      float automatic = BriefingText.scroll(lines, position, speech, textBox.h);
      double elapsed = Math.max(0, Math.min(100, clock - briefDrawTime));
      briefDrawTime = clock;
      String shown = campaign.message;
      if (briefManual >= 0 && clock < briefManualUntil) briefScroll = briefManual;
      else {
        briefManual = -1;
        briefScroll = automatic;
      }
      glue.dialogue.draw(c, shown, textBox.x, textBox.y - briefScroll, textBox.w, 0, 2, 19);
      c.restore();
    }
    if (goals != null) {
      c.save();
      c.translate(glue.shift(goals), 0);
      c.clipRect(goals.rect());
      glue.small.draw(c, campaign.objectives, goals.x, goals.y, goals.w, 0, 2, 0);
      c.restore();
    }
    glue.label(c, 65535, null, true);
    for (int i = 0; i < 4; i++) {
      int type = campaign.portraits[i];
      boolean talk = !waiting && campaign.briefingSpeaking140(i);
      if (briefMovies.get(i) == null)
        briefMovies.set(i, new NativePortrait(art, hud.portraitData, hud.portraitNames));
      NativeArt.Widget w = glue.layout.get(15 + i);
      NativePortrait m = briefMovies.get(i);
      m.target(type, talk, type < 0 ? -1 : NativeBridge.value(223, type));
      if (w != null && type >= 0) {
        float x = w.x + glue.shift(w);
        int layer = c.saveLayer(x, w.y, x + w.w, w.y + w.h, null);
        m.draw(c, x, w.y, w.w, w.h, clock, !modal.isEmpty(), true);
        if (glue.portraitMasks[i] != null) RemasteredArt.draw(c, glue.portraitMasks[i], x, w.y, NativeArt.bitmapPaint(glue.maskPaint));
        c.restoreToCount(layer);
        if (glue.portraitFrames[i] != null) RemasteredArt.draw(c, glue.portraitFrames[i], x, w.y, NativeArt.PIXELS);
        if (talk && glue.speakerFrames[i] != null) RemasteredArt.draw(c, glue.speakerFrames[i], x, w.y, NativeArt.PIXELS);
      }
    }
    glueButton(c, 13, waiting?"Ready":null, waiting?null:this::startBriefingMission140);
    glueButton(c, 14, null, this::cancelBriefingMission140);
    glueButton(
        c,
        20,
        null,
        waiting?null:() -> {
          campaign.replay();
          lastBriefRevision = -1;
        });
  }

  private int lastBriefRevision = -1;
  private double transmissionStart = 0, transmissionLength = 0;
  private float briefScroll = 0, briefManual = -1;
  private double briefManualUntil, briefDrawTime;

  private void loadStory(JSONObject mission) {
    loadStoryPages(mission.optString("opening"), expansion ? 8 : 7, this::showBriefing);
    String original=mission.optString("title"), translated=localizedMissionTitle192(mission);
    for (StoryPage page : story)
      page.text=CampaignTitles192.localizeHeading(page.text,original,translated);
    if (remasteredStory != null) for (RemasteredStory.Page page : remasteredStory.pages)
      page.text=CampaignTitles192.localizeHeading(page.text,original,translated);
  }

  private void loadStoryPages(String opening, int archive, Runnable continuation) {
    closeStory127();
    storyContinuation = continuation;
    storyIndex = 0;
    storyTime = 0;
    if (opening.isEmpty()) return;
    byte[] localizedCore = null;
    for (int slot : GameLocales149.captionCoreSlots()) {
      try {
        byte[] candidate = NativeBridge.asset(slot,opening);
        if (candidate == null || candidate.length > 262144) continue;
        StoryScript151.parse(NativeScenarioText.decode(candidate,0,candidate.length,GameLanguage.charsetFor116(GameLocales149.textCode())));
        localizedCore = candidate; break;
      } catch (RuntimeException malformed) { }
    }
    if (localizedCore == null || !GameLocales149.storyFiles151(opening,true).isEmpty())
      remasteredStory = RemasteredStory.open(opening, art, archive, GameLocales149.textCode());
    if (remasteredStory != null) return;
    try {
      byte[] original151=localizedCore != null ? localizedCore : NativeBridge.asset(archive,opening);
      String base151=original151==null?null:NativeScenarioText.decode(original151,0,original151.length,localizedCore != null ? GameLanguage.charsetFor116(GameLocales149.textCode()) : GameLanguage.charsetFor116(GameLocales149.campaignBaseCode192()));
      String script149=GameLocales149.classicStory151(opening,base151);
      if(script149==null)return;
      for (StoryScript151.Page page151 : StoryScript151.parse(script149)) {
        if (page151.text.isEmpty()) continue;
        StoryPage p = new StoryPage();
        boolean blank = page151.background.endsWith("/blank.pcx");
        byte[] picture = NativeBridge.asset(archive, page151.background);
        byte[] tint = NativeBridge.asset(archive, page151.tint);
        NativeArt.PCX image = blank && picture == null
            ? NativeArt.PCX.blackStoryBackdrop(art.pcxPalette("glue/palnl/backgnd.pcx"))
            : new NativeArt.PCX(picture, false, -1);
        NativeArt.PCX color = blank && tint == null
            ? art.pcx("glue/palnl/tfont.pcx", false, -1)
            : new NativeArt.PCX(tint, false, -1);
        p.sourceBackground = image;
        p.backgroundPath = page151.background;
        p.sourceFont = art.font("16", color, image.palette, 1);
        refreshStoryArtwork141(p);
        p.text = page151.text;
        p.duration = Math.max(1000, Math.min(60000, page151.duration));
        p.lower = page151.lower;
        story.add(p);
      }
    } catch (Exception e) {
      story.clear();
      failure = "Optional campaign story: " + e.getMessage();
    }
  }

  private void refreshStoryArtwork141(StoryPage p) {
    if (p.sourceBackground == null || p.sourceFont == null) return;
    RemasteredArt.pcx(p.backgroundPath, p.sourceBackground);
    p.background = p.sourceBackground.image;
    // Preserve the imported classic glyph shading, and rebuild only the
    // presentation font/caption when the selected HD artwork changes.
    p.font = p.sourceFont.presentation(false).withShadedColor(0xff30e050);
    if (RemasteredArt.enabled()) p.font = p.font.withColor(RemasteredStory.TEXT_COLOR);
    p.layout = null;
    p.caption137 = null;
    p.theater148 = CarbotTheater148.open();
  }

  private void drawStory(Canvas c) {
    if (remasteredStory != null) {
      remasteredStory.draw(c, frontendWidth131);
      add(frontendBounds131(), this::nextStory, true);
      return;
    }
    if (storyIndex >= story.size()) return;
    StoryPage p = story.get(storyIndex);
    int neighbor=storyTime<400?storyIndex-1:storyIndex+1;
    boolean samePicture=neighbor>=0 && neighbor<story.size()
        && p.backgroundPath.equals(story.get(neighbor).backgroundPath);
    if(RemasteredArt.enabled()) {
      if(p.caption137==null||p.caption137.viewportWidth!=frontendWidth131)
        p.caption137=p.theater148==null?new RemasteredStory.Caption(p.font,p.text,frontendWidth131)
            :new RemasteredStory.Caption(p.font,p.text,frontendWidth131,p.theater148.caption(frontendWidth131));
      double duration=Math.max(p.duration,p.caption137.readingDuration());
      float fade=(float)Math.min(1,Math.min(storyTime/400,(duration+800-storyTime)/400));
      float edge=FrontendViewport131.left(frontendWidth131);
      if(p.theater148!=null)p.theater148.clearScreen(c,frontendWidth131);
      if(fade<1 && samePicture) RemasteredStory.drawArtwork(c,p.background,frontendWidth131,p.theater148);
      int layer=c.saveLayerAlpha(edge,0,640-edge,480,Math.max(0,Math.min(255,Math.round(fade*255))));
      RemasteredStory.drawArtwork(c,p.background,frontendWidth131,p.theater148);
      p.caption137.draw(c,p.font,storyTime);
      c.restoreToCount(layer);
      if(p.theater148!=null)p.theater148.draw(c,frontendWidth131);
      add(frontendBounds131(),this::nextStory,true);
      return;
    }
    float alpha =
        (float) Math.min(1, Math.min(storyTime / 400, (p.duration + 800 - storyTime) / 400));
    float left = FrontendViewport131.left(frontendWidth131);
    if(alpha<1 && samePicture)
      RemasteredArt.drawBackdrop(c,p.background,frontendWidth131,NativeArt.PIXELS);
    int layer = c.saveLayerAlpha(left, 0, 640-left, 480, Math.max(0, Math.min(255, (int) (alpha * 255))));
    RemasteredArt.drawBackdrop(c, p.background, frontendWidth131, NativeArt.PIXELS);
    if (p.layout == null) p.layout = StoryLayout.fit(p.font, p.text, p.lower);
    StoryLayout layout = p.layout;
    c.save(); c.translate(32, layout.top);
    c.scale(layout.scale, layout.scale);
    p.font.draw(c, p.text, 0, 0, layout.width, 0, 2, layout.lineHeight);
    c.restore();
    c.restoreToCount(layer);
    add(frontendBounds131(), this::nextStory, true);
  }

  private void closeStory127() {
    if (remasteredStory != null) { remasteredStory.close(); remasteredStory = null; }
    story.clear();
    storyContinuation = null;
  }

  private void finishStory127() {
    Runnable continuation = storyContinuation;
    closeStory127();
    if (continuation != null) continuation.run(); else showBriefing();
  }

  private void nextStory() {
    if (remasteredStory != null) {
      if (remasteredStory.next()) finishStory127();
      return;
    }
    storyTime = 0;
    if (++storyIndex >= story.size()) finishStory127();
  }

  private void showResults() {
    try {
      closeGlue(); closeBriefMovies();
      recordPlayerStatistics195(lastOutcome);
      String scores=NativeBridge.text(9);
      boolean observer=localObserver159()||lastOutcome==4;
      int resultRace=NativeResults.presentationRace162(missionRace,observer,scores,new Random().nextInt(3));
      results = new NativeResults(art, resultRace, lastOutcome, scores, observer);
      updateClock225();
      results.elapsed = (int)(matchMs225 / 1000);
      results.rank225();
      results.playerName = selectedProfile;
      if(scrMatch200!=null && scrSlot200>=0){
        for(int i=0;i<scrGameNames202.length;i++)if(scrGameNames202[i]!=null&&!scrGameNames202[i].isEmpty())results.slotNames[i]=scrGameNames202[i];
        if(scrHostSlot201>=0)results.slotNames[scrHostSlot201]=scrMatch200.hostName;
        results.slotNames[scrSlot200]=selectedProfile;
      }
      System.arraycopy(authoredPlayerNames105(),0,results.authoredNames105,0,8);
      if(nearby!=null)for(int i=0;i<8;i++)if(nearby.occupants[i]>=0)results.slotNames[i]=nearby.names[i];
      musicRace162(observer?"victory":MatchOutcome.music(lastOutcome),resultRace);
      page = "results";
      modal = "";
      logicalWidth = 640;
      pendingScreen = null; lastTime = 0; slideLocked = false; hoverButton = -1;
    } catch (Exception e) {
      error(e);
    }
  }

  private void nextMission() {
    if (lastOutcome == 1 && currentMission != null) {
      CinematicCatalog.Entry film = CinematicCatalog.after(currentMission.optInt("code"));
      if (film != null && playCinematic(film.file, film.expansion(), this::afterVictoryMovie127, false)) return;
    }
    afterVictoryMovie127();
  }

  private void afterVictoryMovie127() {
    int code = currentMission == null ? 0 : currentMission.optInt("code");
    if (lastOutcome == 1 && (code == 210 || code == 510)) {
      loadStoryPages(code == 510 ? "rez/epilogx.txt" : "rez/epilog.txt",
          code == 510 ? 8 : 7, this::advanceMission);
      if (remasteredStory != null || !story.isEmpty()) {
        closeGlue();
        page = "story"; logicalWidth = 640; modal = "";
        return;
      }
    }
    advanceMission();
  }

  private void advanceMission() {
    if (multiplayerGame) { showMain(); return; }
    if (NativeScenarioChain112.shouldFollow(lastOutcome,multiplayerGame,replayGame,currentMission!=null,customSetup.useMapSettings,campaign==null?"":campaign.next)) {
      followScenario112(campaign.next);return;
    }
    if (lastOutcome == 1 && currentMission != null) {
      JSONObject next=nextCampaignMission152();
      if(next!=null&&installed(next)) {
        loadMission152(next,campaignProfile,true);
        return;
      }
    }
    showCampaign();
  }

  private JSONObject nextCampaignMission152() {
    if(currentMission==null)return null;
    String next=campaign==null?"":campaign.next;
    next=next.replace('\\','/').toLowerCase(Locale.ROOT);
    String basename=next.substring(next.lastIndexOf('/')+1).replaceAll("\\.(scm|scx)$", "");
    int code=currentMission.optInt("next");
    String canonical=CampaignCatalog.supported(code)?CampaignCatalog.id(code):"";
    for(int i=0;i<missions.length();i++) {
      JSONObject m=missions.optJSONObject(i);String[] parts=m.optString("prefix").split("/");
      if(CampaignProgress.nextVariant(currentMission.optString("id"),canonical,m.optString("id"))
          &&m.optString("game").equals(currentMission.optString("game"))
          &&!m.optString("id").equals(currentMission.optString("id"))
          &&parts.length>0&&parts[parts.length-1].equals(basename)) {code=m.optInt("code");break;}
    }
    for(int i=0;i<missions.length();i++)if(missions.optJSONObject(i).optInt("code")==code)return missions.optJSONObject(i);
    return null;
  }

  private void followScenario112(String requested) {
    try {
      File next=NativeScenarioChain112.resolve(gameFiles,activeMapName112,requested);
      inspectMap(next);requireMapExpansion116(expansion);
      MatchSetup selected=NativeScenarioChain112.setup(customSetup,customMapInfo,preferredEudTiming(next),preferredEudOptions109(next));
      validateCustomSetup(selected,false);
      customSetup=selected;customMap=next;customRace=selected.races[selected.firstHumanSlot()];multiplayerSetup=false;
      prefs.edit().putString("custom-map",next.getName()).apply();
      startSkirmish(customRace,next);
    } catch(Exception e) {
      String message=e.getMessage();showMain();multiplayerSetup=false;showCustom();hint=message;modal="map-error";
    }
  }

  private boolean importingMaps;
  private MapImportState.Snapshot mapImport;
  private String mapImportMessage="";

  private void pickMapImport() {
    final boolean multiplayer=multiplayerSetup,bw=multiplayerSetup?nearbyExpansion:expansion;
    activity.runOnUiThread(()->activity.pickNativeMap(multiplayer,bw));
  }

  void mapImportChanged(MapImportState.Snapshot state) {
    enqueue(()->{
      MapImportState.Snapshot current=MapImportState.snapshot();
      if(current==null||current.id!=state.id)return;
      if(mapImport!=null&&mapImport.id==current.id&&mapImport.revision==current.revision)return;
      if(!page.equals("custom")) {
        multiplayerSetup=current.multiplayer;
        if(multiplayerSetup)nearbyExpansion=current.expansion;else expansion=current.expansion;
        showCustom();
      }
      mapImport=current;importingMaps=current.running;mapImportMessage=current.message;
      if(!current.running&&current.collection!=null) {
        // Reveal the imported set rather than silently hiding a whole BW pack
        // behind the StarCraft browser's content-admission filter.
        mapFilter113=0;prefs.edit().putInt("map-filter113",0).apply();
        mapCatalog113=NativeMapCatalog113.entries(gameFiles);
        MapImportView162.Plan view=MapImportView162.plan(current,mapCatalog113,mapExpansion116(),mapSort113);
        if(view.switched) {
          if(multiplayerSetup)nearbyExpansion=view.expansion;
          else {expansion=view.expansion;prefs.edit().putBoolean("expansion",expansion).apply();}
          mapImportMessage+="\n\nShowing imported maps in Brood War.";
        }
        customMaps=view.visible;
        if(view.selected!=null) {
          modal="";
          selectCustomMap(view.selected);
          mapOffset=Math.min(mapMaxOffset(),Math.max(0,customMaps.indexOf(view.selected))*22);
          if(modal.equals("map-error")&&!hint.isEmpty())mapImportMessage+="\n\nPreview unavailable: "+hint;
        } else refreshMapBrowser113();
      }
      mapImportStatus=current.running?"Importing maps...":current.accepted>0?current.accepted+(current.accepted==1?" map imported.":" maps imported."):"No maps imported.";
      cancelGesture();buttons.clear();menuCaptions.clear();modal="map-import";
    });
  }

  private void closeMapImport() {
    if(mapImport==null||!MapImportState.dismiss(mapImport.id))return;
    cancelGesture();buttons.clear();menuCaptions.clear();modal="";mapImport=null;
    importingMaps=false;mapImportStatus="";mapImportMessage="";
  }

  private boolean drawMapImport(Canvas c) {
    if(!modal.equals("map-import")||glue==null)return false;
    float x=(logicalWidth-520)/2f,y=100;
    dimBackground134(c, 0x38000000);
    paint.setColor(0xd0000000);c.drawRect(x,y,x+520,y+280,paint);
    redBorder(c,x,y,520,280,false);redBorder(c,x+3,y+3,514,274,false);
    String heading=importingMaps?"Importing maps":mapImport!=null&&mapImport.accepted>0?"Import complete":"Unable to import maps";
    uiLine(c,heading,glue.large,x+24,y+18,472,28,1,2);
    List<String> lines=glue.small.lines(mapImportMessage,464);
    int lineHeight=Math.max(15,glue.small.height+3),rows=144/lineHeight;
    c.save();c.clipRect(x+28,y+62,x+492,y+206);
    for(int i=0;i<Math.min(rows,lines.size());i++) {
      String line=lines.get(i);
      if(i==rows-1&&lines.size()>rows)line=NativeResults.fit(glue.small,line+"...",464);
      glue.small.draw(c,line,x+28,y+62+i*lineHeight,464,0,2,0);
    }
    c.restore();
    if(importingMaps)uiLine(c,"Please wait...",glue.dialogue,x+28,y+226,464,26,1,4);
    else redButton(c,"Close",x+180,y+224,160,30,this::closeMapImport,true);
    return true;
  }

  private NativeSaves saveStore() {return new NativeSaves(multiplayerSaves?new File(files,"multiplayer"):files);}

  private void releaseSavedMap() {
    if (activeMapSource!=null && activeMapSource.getName().startsWith("saved-map-")) activeMapSource.delete();
    activeMapSource=null;activeMapName112="";
  }

  private void openSaves(boolean writing) {
    if(replayGame)return;
    if(nearby!=null&&!nearby.host)return;
    if(page.equals("game"))multiplayerSaves=nearby!=null;
    cancelGesture();saveMode=writing?"save":"load";saveMessage="";
    for(int i=0;i<savedSlots.length;i++) {
      savedSlots[i]=null;savedSlotErrors[i]="";
      try {savedSlots[i]=saveStore().info(i);}
      catch(FileNotFoundException empty) {}
      catch(Exception e) {savedSlotErrors[i]="Unreadable save";}
    }
    modal=saveMode;
  }

  private boolean drawSaves(Canvas c) {
    if(!modal.equals("save")&&!modal.equals("load")&&!modal.startsWith("save-"))return false;
    dimBackground134(c, 0x80000000);
    float x=(logicalWidth-440)/2f;panel(c,x,32,440,416);
    text(c,saveMode.equals("save")?"Save Game":"Load Game",x+16,46,408,1,2);
    if(modal.equals("save-wait")){body(c,saveMessage,x+24,110,392,220);return true;}
    if(modal.equals("save-done")) {
      body(c,saveMessage,x+24,110,392,220);
      button(c,"Resume Game",x+112,388,216,32,()->modal="",true);return true;
    }
    if(modal.equals("save-error")) {
      body(c,saveMessage,x+24,110,392,220);
      button(c,"Back",x+112,388,216,32,()->modal=saveMode,true);return true;
    }
    if(modal.equals("save-confirm")) {
      body(c,saveMode.equals("save")?"Replace the game in Slot "+(pendingSaveSlot+1)+"?":"Load Slot "+(pendingSaveSlot+1)+"?\nUnsaved progress in the current game will be lost.",x+24,110,392,190);
      button(c,saveMode.equals("save")?"Replace Save":"Load Game",x+24,340,184,36,()-> {if(saveMode.equals("save"))saveSlot(pendingSaveSlot);else loadSlot(pendingSaveSlot);},true);
      button(c,"Cancel",x+232,340,184,36,()->modal=saveMode,true);return true;
    }
    for(int i=0;i<savedSlots.length;i++) {
      final int slot=i;JSONObject info=savedSlots[i];float y=84+i*48;
      String title="Slot "+(i+1)+" — "+(info==null?(savedSlotErrors[i].isEmpty()?"Empty":savedSlotErrors[i]):info.optString("name","Saved game"));
      if(title.length()>48)title=title.substring(0,45)+"...";
      boolean enabled=saveMode.equals("save")||info!=null;
      paint.setColor(enabled?0xff142540:0xff111820);c.drawRect(x+20,y,x+420,y+43,paint);
      text(c,title,x+28,y+4,384,0,enabled?2:4);
      if(info!=null) {
        long seconds=PlayerStatistics195.displaySeconds243(info.optInt("frame"));
        String date=new java.text.SimpleDateFormat("MMM d, HH:mm",Locale.getDefault()).format(new Date(info.optLong("created")));
        text(c,date+"   •   "+seconds/60+":"+String.format(Locale.ROOT,"%02d",seconds%60),x+28,y+24,384,0,4);
      }
      add(new RectF(x+20,y,x+420,y+43),()-> {
        pendingSaveSlot=slot;
        if((saveMode.equals("save")&&(savedSlots[slot]!=null||!savedSlotErrors[slot].isEmpty()))||(!saveMode.equals("save")&&activeGame))modal="save-confirm";
        else if(saveMode.equals("save"))saveSlot(slot);else loadSlot(slot);
      },enabled);
    }
    button(c,"Cancel",x+112,388,216,32,this::modalBack,true);return true;
  }

  private void saveSlot(int slot) {
    try {
      if(!activeGame||!page.equals("game"))throw new IOException("Start a game before saving.");
      if(nearby!=null) {
        modal="save-wait";saveMessage="Saving game…";
        nearby.save(bytes->{try {
          JSONObject details=new JSONObject();details.put("name",customName);details.put("missionCode",0);details.put("race",missionRace);details.put("frame",NativeBridge.value(8,0));details.put("expansion",expansion);details.put("multiplayer",true);details.put("setup",nearby.savedSetup().json());
          saveStore().write(slot,details,bytes,activeMapSource);saveStore().info(slot);
          saveMessage="Multiplayer game saved in Slot "+(slot+1)+". The host can load it here or from Multiplayer.";modal="save-done";
        }catch(Exception e){saveMessage="Could not save: "+e.getMessage();modal="save-error";}});return;
      }
      JSONObject info=new JSONObject();info.put("name",currentMission!=null?currentMission.optString("title","Campaign"):customName);
      info.put("missionCode",missionCode);info.put("race",missionRace);info.put("frame",NativeBridge.value(8,0));
      info.put("expansion",expansion);info.put("skirmishExpansion",expansion);info.put("botSlot",customBotSlot);info.put("opponentRace",opponentRace);info.put("originalTerranAi",opponentRace==1);info.put("terranAiLevel",terranAiLevel);info.put("profile",selectedProfile);
      if(currentMission!=null){
        info.put("campaignProfile",campaignProfile);
        info.put("campaignAudioBinding193",campaignAudioBinding193);
      }
      if(statisticsSession195!=null&&statisticsSession195.mode!=PlayerStatistics195.MULTIPLAYER)
        info.put(PlayerStatistics195.SAVE_KEY,statisticsSession195.json());
      updateClock225();info.put("matchMs225",matchMs225);
      info.put("speed",speed);info.put("zoom",zoom);info.put("instant",instant);
      if(missionCode==0){info.put("setup",customSetup.json());info.put("sourceMap112",activeMapName112);}
      if(currentMission!=null)info.put("mission",currentMission);
      if(campaign!=null) {
        JSONObject dialogue=campaign.save();
        byte[] rows=NativeBridge.saveCaptionRows();
        if(rows!=null)dialogue.put("captionRows",android.util.Base64.encodeToString(rows,android.util.Base64.NO_WRAP));
        if(missionCode>0)dialogue.put("voiceMuteScope",NativeBridge.value(76,0));
        info.put("dialogue",dialogue);
      }
      saveStore().write(slot,info,NativeBridge.saveState(),activeMapSource);
      // Recover/read back the committed manifest before reporting success.
      saveStore().info(slot);saveMessage="Game saved in Slot "+(slot+1)+".";modal="save-done";hint="";
    } catch(Exception e) {saveMessage="Could not save: "+e.getMessage();modal="save-error";}
  }

  private void loadSlot(int slot) {
    if(!requireCurrentImports160())return;
    NativeSaves.Loaded saved=null;boolean replaced=false;
    try {
      // Validate hashes and extract before replacing the current game.
      saved=saveStore().read(slot,cache);JSONObject info=saved.info;
      if(multiplayerSaves) {
        if(!info.optBoolean("multiplayer"))throw new IOException("Not a multiplayer save");
        RoomSnapshot.decode(saved.state);MatchSetup settings=MatchSetup.read(info.getJSONObject("setup"),true);
        NativeBridge.open(3,saved.map.getPath());byte[] chk=nearbyMapBytes(saved.map,settings);
        boolean bw=info.optBoolean("expansion",true);nearbyResuming=true;
        if(nearby!=null&&nearby.host&&!nearby.closed){nearby.reload(chk,info.optString("name","Saved game"),bw,settings,saved.state);}
        else {
          nearbySetup=settings;nearbyResume=saved.state;customRace=settings.races[settings.firstHumanSlot()];nearbyExpansion=bw;
          customMap=NativeData.nearbyMap(chk,cache);inspectMap(customMap);resumeHostSetup199();
        }
        saved.close();return;
      }
      if(info.optInt("missionCode",0)==0 && info.optInt("botSlot",1)>0 && !info.has("opponentRace") && !info.optBoolean("originalTerranAi",false))
        throw new IOException("This save uses the removed Zerg skirmish AI (legacy external bot). Start a new skirmish; current native AI saves still work.");
      closeBriefMovies();closeGlue();if(hud!=null){hud.close();hud=null;}
      missionCode=info.getInt("missionCode");missionRace=info.getInt("race");expansion=missionCode==0 ? info.optBoolean("skirmishExpansion",true) : info.optBoolean("expansion");
      currentMission=info.optJSONObject("mission");customBotSlot=info.optInt("botSlot",1);opponentRace=Math.max(0,Math.min(2,info.optInt("opponentRace",1)));terranAiLevel=Math.max(0,Math.min(MatchSetup.DIFFICULTIES112.length-1,info.optInt("terranAiLevel",0)));
      prepareBattlefield204();
      NativeBridge.open(3,saved.map.getPath());replaced=true;
      campaignAudioBinding193=info.optInt("campaignAudioBinding193",0);
      if(missionCode>0)NativeBridge.setCampaignAudioBinding193(campaignAudioBinding193);
      if(missionCode==0&&info.has("setup")) {
        customSetup=MatchSetup.read(info.getJSONObject("setup"),false);
        inspectMap(saved.map);validateCustomSetup(customSetup,false);
        NativeBridge.configuredInit(customSetup.localSlot159(),customSetup.races,customSetup.controllers,customSetup.difficulty,expansion,customSetup.freeForAll,false,customSetup.teams,customSetup.teamGame,customSetup.heroMode,customSetup.useMapSettings,customSetup.colors,localPlayerNames159(),customSetup.localSlot159(),customSetup.nativeEudTiming(),customSetup.nativeEudOptions109(),customSetup.matchOptions113,customSetup.localObserver159);
      }else {
        if(missionCode==0){customSetup=new MatchSetup(false);Arrays.fill(customSetup.controllers,0);customSetup.controllers[0]=1;customSetup.races[0]=missionRace;customSetup.starts=Math.max(1,customBotSlot+1);customSetup.difficulty=terranAiLevel;
          if(customBotSlot>0){customSetup.controllers[customBotSlot]=2;customSetup.races[customBotSlot]=opponentRace;}}
        NativeBridge.command(20,customBotSlot,opponentRace,terranAiLevel,expansion?2:1);NativeBridge.init(640,480,missionCode,missionRace);
      }
      NativeBridge.restoreState(saved.state);
      replayGame=false;observerStats159=null;observerStatsAt159=-1;
      if(missionCode==0){customSetup.validateRestoredEudOptions109(NativeBridge.value(61,0));customSetup.validateRestoredObserver159(NativeBridge.value(64,0)!=0);}
      campaignProfile=campaignProgress.savedOwner(info);
      restorePlayerStatistics195(info);
      releaseSavedMap();activeMapSource=saved.map;
      activeMapName112=info.optString("sourceMap112","");if(activeMapName112.isEmpty()&&missionCode==0&&customSetup.useMapSettings)activeMapName112=NativeMaps.savedSourceName112(gameFiles,saved.map);
      campaign=missionCode>0?campaignMissionDialogue219(currentMission.getInt("player")):customSetup.useMapSettings?new NativeCampaign(NativeBridge.chk(),customSetup.firstHumanSlot(),true):null;
      if(campaign!=null) {
        if(info.has("dialogue")) {
          JSONObject dialogue=info.getJSONObject("dialogue");
          campaign.restore(dialogue);
          if(dialogue.has("captionRows")) {
            String rows=dialogue.getString("captionRows");
            if(rows.length()>3868)throw new IOException("Invalid saved caption data");
            NativeBridge.restoreCaptionRows(android.util.Base64.decode(rows,android.util.Base64.DEFAULT));
          }
          int scope=dialogue.optInt("voiceMuteScope");
          if(missionCode>0 && (scope==1 || scope==2))
            NativeBridge.command(54,scope,campaign.missionText,campaign.missionVoice,0);
        } else campaign.enterMission();
      }
      customName=info.optString("name","Custom Game");instant=info.optBoolean("instant");
      speed=Math.max(2.625,Math.min(167,info.optDouble("speed",42)));zoom=zoomRange.limit((float)info.optDouble("zoom",1));
      timedFrame225=Math.max(0,NativeBridge.value(8,0));
      matchMs225=Math.max(0,info.optDouble("matchMs225",timedFrame225*speed));
      hud=createHud(missionRace);activeGame=true;page="game";modal="menu";startupTips=false;
      refreshEudInput95();
      lastOutcome=NativeBridge.value(7,0);nextScenario="";errorSeq=-1;pendingScreen=null;hint="Game loaded";hintUntil=clock+4000;
      resizeWorld();NativeBridge.command(6,1,0,0,0);
      renderWorld132(world,0,clock);music("game");accumulator=0;lastTime=0;
      if(campaign!=null&&missionCode>0) {
        String owner=campaignProgress.playerName(campaignProfile);
        if(!owner.isEmpty()&&!owner.equals(selectedProfile)){selectedProfile=owner;saveProfiles();}
        if(currentMission!=null&&campaignProgress.unlockScenario(campaignProfile,currentMission.optString("id")))saveCampaignProgress();
      }
      recordPlayerStatistics195(lastOutcome);
      recordCampaignCompletion(lastOutcome);
      recordCampaignStarted156();
    } catch(Exception e) {
      if(saved!=null)saved.close();
      if(replaced){NativeBridge.endGame();activeGame=false;page="main";logicalWidth=640;campaign=null;releaseSavedMap();}
      saveMessage="Could not load: "+e.getMessage();modal="save-error";
    }
  }

  private byte[][] localPlayerNames159() {
    return customSetup.localObserver159?PlayerNames96.encode(new String[8]):PlayerNames96.solo(customSetup.localSlot159(),selectedProfile);
  }

  private void startSkirmish(int race, File map) {
    if(!requireCurrentImports160())return;
    replayGame=false;observerStats159=null;observerStatsAt159=-1;
    try {
      if (map == null) {
        map = new File(cache, "weave.scx");
        if (!map.exists())
          try (InputStream in = activity.getAssets().open("native/weave.scx");
              FileOutputStream out = new FileOutputStream(map)) {
            byte[] b = new byte[65536];
            int n;
            while ((n = in.read(b)) != -1) out.write(b, 0, n);
          }
      }
      inspectMap(map);requireMapExpansion116(expansion);customSetup.prepareObserverLobby160();validateCustomSetup(customSetup,false);
      closeGlue();
      closeBriefMovies();
      if (hud != null) hud.close();
      missionCode = 0;
      int localPlayer=customSetup.localSlot159();
      missionRace = customSetup.useMapSettings?customSetup.races[localPlayer]:race;
      currentMission = null;
      campaign = null;
      NativeBridge.open(3, map.getPath());
      releaseSavedMap(); activeMapSource = map;activeMapName112=NativeMaps.sourceName112(map);
      if(!customSetup.useMapSettings)customSetup.races[0]=race;
      prepareBattlefield204();
      NativeBridge.configuredInit(localPlayer,customSetup.races,customSetup.controllers,customSetup.difficulty,expansion,customSetup.freeForAll,false,customSetup.teams,customSetup.teamGame,customSetup.heroMode,customSetup.useMapSettings,customSetup.colors,localPlayerNames159(),customSetup.localSlot159(),customSetup.nativeEudTiming(),customSetup.nativeEudOptions109(),customSetup.matchOptions113,customSetup.localObserver159);
      campaign=customSetup.useMapSettings?new NativeCampaign(NativeBridge.chk(),localPlayer,true):null;
      speed=customSetup.frameMs();multiplayerGame=false;multiplayerSaves=false;multiplayerSetup=false;
      if(customSetup.localObserver159){statisticsSession195=null;observerStatsAt159=-1;}
      else beginPlayerStatistics195(campaignProgress.playerId(selectedProfile),PlayerStatistics195.CUSTOM);
      activeGame = true;
      resizeWorld();
      renderWorld132(world, 0, clock);
      hud = createHud(missionRace);
      lastOutcome = 0;nextScenario=""; commandError = ""; errorSeq = -1;
      instant = false;
      if(campaign!=null&&!campaign.actions.isEmpty()){music("briefing");showBriefing();}else startMission();
    } catch (Exception e) {
      error(e);
    }
  }

  // Gesture decisions run on the same worker as the engine, eliminating input races.
  private float lastTapX, lastTapY, downX, downY, lastX, lastY, pinchDistance, pinchZoom;
  private long downAt, lastTapAt;
  private String gesture = "";
  private Button pressed;

  private boolean targeting;
  private boolean placement = false;
  private boolean interruptedPlacement136;
  private int placeX, placeY;
  private RectF placementButtonRow;
  private final CameraPan cameraPan = new CameraPan();
  private final EudScroll102 eudDesktopScroll102 = new EudScroll102(index -> NativeBridge.value(50, index));
  private final EudScroll102 eudTouchScroll102 = new EudScroll102(index -> NativeBridge.value(50, index));
  private final EudScroll102 eudPadScroll102 = new EudScroll102(index -> NativeBridge.value(50, index));

  private float physicalScale() {
    return Math.min(physicalWidth / (float) logicalWidth, physicalHeight / 480f);
  }

  private float lx(float x) {
    float s = Math.min(physicalWidth / (float) logicalWidth, physicalHeight / 480f);
    return (x - (physicalWidth - logicalWidth * s) / 2) / s;
  }

  private float ly(float y) {
    float s = Math.min(physicalWidth / (float) logicalWidth, physicalHeight / 480f);
    return (y - (physicalHeight - 480 * s) / 2) / s;
  }

  @Override
  public boolean onTouchEvent(MotionEvent event) {
    if(handleDesktopMotion(event))return true;
    MotionEvent copy = MotionEvent.obtain(event);
    enqueue(
        () -> {
          try {
            if(copy.getActionMasked()==MotionEvent.ACTION_DOWN){resetDesktop(true);resetGamepad();}
            touch(copy);
          } finally {
            copy.recycle();
          }
        });
    return true;
  }

  private final CommandHover commandHover = new CommandHover();
  private int hoverButton = -1;
  private long lastMenuHoverMs = -200;

  @Override
  public boolean onHoverEvent(MotionEvent event) {
    if(handleDesktopMotion(event))return true;
    final float x = event.getX(), y = event.getY();
    final boolean leave = event.getActionMasked() == MotionEvent.ACTION_HOVER_EXIT;
    enqueue(() -> updateHover(lx(x), ly(y), leave));
    return true;
  }

  private void updateHover(float x, float y, boolean leave) {
    menuHoverX=leave?-1:x;menuHoverY=leave?-1:y;
    commandHover.hover(x, y, leave || !page.equals("game") || !modal.isEmpty() || hud == null || placementButtonAt(x, y));
    int hot = -1;
    if (!leave && modal.isEmpty() && pendingScreen == null && glue != null)
      for (NativeArt.Widget w : glue.layout.widgets) if (w.type == 14) {
        RectF r = w.hit(); r.offset(glue.shift(w), glue.shiftY(w));
        if (r.contains(x, y)) hot = w.id;
      }
    if (!leave && modal.isEmpty() && pendingScreen == null && page.equals("results") && results != null && results.ready())
      for (NativeArt.Widget w : results.layout.widgets)
        if ((w.id >= 3 && w.id <= 7 || w.id == 61 && results.canSave) && w.hit().contains(x,y)) hot = w.id;
    if (glue != null) glue.hot = hot;
    if(!leave && hot<0 && (modal.isEmpty()||modal.startsWith("profile-")) && pendingScreen==null && glue!=null && !glue.exiting && glue.transitionDone())
      for(int i=0;i<buttons.size();i++)if(buttons.get(i).enabled && buttons.get(i).rect.contains(x,y)){hot=100000+i;break;}
    if (hot != hoverButton && hot >= 0 && !page.equals("game")) {
      long now = android.os.SystemClock.uptimeMillis();
      if (now - lastMenuHoverMs >= 200) {
        sfx("mouseover");
        lastMenuHoverMs = now;
      }
    }
    hoverButton = hot;
  }

  private void touch(MotionEvent e) {
    int action = e.getActionMasked();
    float x = lx(e.getX()), y = ly(e.getY());
    long time = e.getEventTime();
    if(action==MotionEvent.ACTION_DOWN)syncSelectionOcclusion113(true);
    if(eudMouseTouch105(e,x,y))return;
    if (pendingScreen != null) return;
    if (action == MotionEvent.ACTION_CANCEL) {
      interruptInputNow136();
      if (glue != null) glue.hot = -1;
      if (page.equals("results")) hoverButton = -1;
      return;
    }
    // Recognize a box before HUD routing: the first move can jump straight
    // onto a control, while the gesture still belongs to its world origin.
    if (action == MotionEvent.ACTION_MOVE && gesture.equals("tap")
        && Math.hypot(x-downX,y-downY) > 10 / physicalScale()
        && (oneShotSelect || !targeting && controls.dragGesture(time-downAt).equals("box"))) {
      gesture = "box";
      NativeBridge.command(0, (int)(downX/zoom), (int)(downY/zoom), 0, 0);
      NativeBridge.command(1, 1, 1, (int)(downX/zoom), (int)(downY/zoom));
    }
    if (blockPlacementTouch(action, x, y)) return;
    if (blockWorldTouch113(action, x, y)) return;
    if (action == MotionEvent.ACTION_POINTER_DOWN
        && e.getPointerCount() > 1
        && page.equals("game")
        && modal.isEmpty()
        && Arrays.asList("tap", "pan", "box", "place", "aim", "pinch").contains(gesture)) {
      // A finger can be lifted and put back while the other stays down. Re-baseline
      // distance, zoom and midpoint so the next pinch continues from the current view.
      cameraPan.reset();eudDesktopScroll102.reset();eudTouchScroll102.reset();eudPadScroll102.reset();
      gesture = "pinch";
      oneShotSelect = false;
      pinchDistance = (float) Math.hypot(e.getX(0) - e.getX(1), e.getY(0) - e.getY(1));
      pinchZoom = zoom;
      lastX = lx((e.getX(0) + e.getX(1)) / 2);
      lastY = ly((e.getY(0) + e.getY(1)) / 2);
      NativeBridge.command(5, 0, 0, 0, 0);
      placement = false;
      return;
    }
    if (gesture.equals("pinch")) {
      if (action == MotionEvent.ACTION_MOVE && e.getPointerCount() > 1) {
        float d = (float) Math.hypot(e.getX(0) - e.getX(1), e.getY(0) - e.getY(1));
        float midX = lx((e.getX(0) + e.getX(1)) / 2), midY = ly((e.getY(0) + e.getY(1)) / 2);
        double dx = (lastX - midX) * controls.panFactor() / zoom;
        double dy = (lastY - midY) * controls.panFactor() / zoom;
        lastX = midX; lastY = midY;
        float z =
            zoomRange.limit((float) (pinchZoom * Math.pow(d / Math.max(1, pinchDistance), controls.pinchSpeed)));
        if (controls.pinchZoom && Math.abs(z - zoom) > .01) {
          zoomAt(z, midX, midY, dx, dy);
        } else {
          panCamera(dx, dy);
        }
      }
      if (action == MotionEvent.ACTION_UP) {
        gesture = "";
        saveSettings();
      }
      return;
    }
    if (action == MotionEvent.ACTION_DOWN) {
      cameraPan.reset();eudDesktopScroll102.reset();eudTouchScroll102.reset();eudPadScroll102.reset();
      commandHover.cancel();
      downX = lastX = x;
      downY = lastY = y;
      downAt = time;
      scrollingList = modal.equals("map-details") && new MapDetailsLayout(logicalWidth).description.contains(x,y) ? "map-details"
          : modal.equals("missions") && missionViewport.contains(x, y) ? "missions"
          : modal.isEmpty() && page.equals("custom") && mapViewport.contains(x,y) ? "maps"
          : modal.isEmpty() && inRoomPicker199() && RoomPicker199.contains(x,y) ? "rooms"
          : modal.isEmpty() && page.equals("registry") && profileViewport.contains(x, y) ? "profiles" : "";
      listVelocity = 0;
      listStart = currentListOffset();
      listMoveTime = time;
      pressed = null;
      if ((glue != null || page.equals("results")) && modal.isEmpty()) updateHover(x, y, false);
      for (int i = buttons.size() - 1; i >= 0; i--) {
        Button b = buttons.get(i);
        if (b.rect.contains(x, y)) {
          pressed = b;
          break;
        }
      }
      if (pressed != null) {
        if (pressed.graphicsSwitch) { graphicsSwitchDragging = false; graphicsSwitchPreview = remasteredGraphics(); }
        if (pressed.slider != null) pressed.slider.accept(Math.max(0, Math.min(1, (pressed.vertical?(y-pressed.rect.top)/pressed.rect.height():(x-pressed.rect.left)/pressed.rect.width()))));
        gesture = "button";
        return;
      }
      if (page.equals("briefing") && modal.isEmpty() && glue != null) {
        NativeArt.Widget box = glue.layout.get(65526);
        if (box != null && box.rect().contains(x, y)) {
          gesture = "brief";
          return;
        }
      }
      if (!page.equals("game") || !modal.isEmpty()) {
        gesture = "list";
        return;
      }
      if (hud.minimap.contains(x, y)) {
        gesture = "mini";
        mini(x, y, false);
        return;
      }
      NativeHud.Hit hit = hud.hit(x, y);
      if (hit != null) {
        commandHover.begin(hit, x, y, time);
        gesture = "command";
        return;
      }
      if (!gamepadWorld(x, y)) {
        gesture = "";
        return;
      }
      if (NativeBridge.value(0, 0) == 2) {
        gesture = "place";
        aim(x, y);
        return;
      }
      targeting = !oneShotSelect && NativeBridge.value(17, ((int) (x / zoom) << 16) | ((int) (y / zoom) & 65535)) == 2;
      gesture = "tap";
    } else if (action == MotionEvent.ACTION_MOVE) {
      float distance = (float) Math.hypot(x - downX, y - downY);
      if (gesture.equals("brief") && glue != null) {
        NativeArt.Widget box = glue.layout.get(65526);
        float limit = briefScrollLimit(box);
        if (distance >= 6) {
          briefManual = Math.max(0, Math.min(limit, briefScroll + lastY - y));
          briefScroll = briefManual;
          briefManualUntil = clock + 2500;
        }
        lastY = y;
        return;
      }
      if (gesture.equals("button")) {
        if (pressed != null && pressed.graphicsSwitch) {
          if (distance > 6) graphicsSwitchDragging = true;
          graphicsSwitchPreview = x >= pressed.rect.centerX();
          return;
        }
        if (pressed != null && pressed.slider != null) {
          pressed.slider.accept(Math.max(0, Math.min(1, (pressed.vertical?(y-pressed.rect.top)/pressed.rect.height():(x-pressed.rect.left)/pressed.rect.width()))));
          return;
        }
        // Holding a small group button must tolerate normal finger jitter.
        // The previous fixed ten-physical-pixel cutoff silently discarded it
        // even while the finger was still inside the button.
        if (pressed!=null && (pressed.controlGroup ? !pressed.rect.contains(x,y) : distance > 10 / physicalScale())) {
          pressed = null;
          if (!scrollingList.isEmpty()) gesture = "list";
        }
        if (!gesture.equals("list")) return;
      }
      if (gesture.equals("command")) {
        commandHover.move(x, y, time, 10 / physicalScale());
        return;
      }
      if (gesture.equals("mini")) {
        mini(x, y, false);
        return;
      }
      if (gesture.equals("place")) {
        aim(x, y);
        return;
      }
      if (gesture.equals("list") && !scrollingList.isEmpty()) {
        setListOffset(listStart + downY - y);
        listVelocity = .3f * listVelocity + .7f * Math.max(-.75f, Math.min(.75f, (lastY - y) / Math.max(8, time - listMoveTime)));
        lastY = y;
        listMoveTime = time;
        return;
      }
      if (gesture.equals("tap") && distance > 10 / physicalScale()) {
        gesture = oneShotSelect ? "box" : targeting ? "aim" : controls.dragGesture(time - downAt);
        if (gesture.equals("box")) {
          NativeBridge.command(0, (int) (downX / zoom), (int) (downY / zoom), 0, 0);
          NativeBridge.command(1, 1, 1, (int) (downX / zoom), (int) (downY / zoom));
        }
      }
      if (gesture.equals("box") || gesture.equals("aim")) NativeBridge.command(0, (int) (x / zoom), (int) (y / zoom), 0, 0);
      else if (gesture.equals("pan"))
        panCamera((lastX - x) * controls.panFactor() / zoom, (lastY - y) * controls.panFactor() / zoom);
      lastX = x;
      lastY = y;
    } else if (action == MotionEvent.ACTION_UP) {
      String mode = gesture;
      gesture = "";
      if (glue != null) glue.hot = -1;
      if (page.equals("results")) hoverButton = -1;
      hoverButton = -1;
      if (mode.equals("list")) {
        if (time - listMoveTime > 80) listVelocity = 0;
        return;
      }
      if (mode.equals("brief")) {
        briefManualUntil = clock + 2500;
        return;
      }
      if (mode.equals("button")) {
        Button b = pressed;
        pressed = null;
        if (b != null && b.placementButton && !placementButtonAt(x, y)) return;
        if (b != null && b.graphicsSwitch) {
          if (b.rect.contains(x, y)) switchGraphics(graphicsSwitchDragging ? graphicsSwitchPreview : !remasteredGraphics());
          graphicsSwitchDragging = false;
          return;
        }
        if (b != null && b.slider != null) return;
        if (b != null && b.enabled && b.rect.contains(x, y)) {
          if (!page.equals("story") && !page.equals("movie"))
            sfx(page.equals("game") ? "button" : MENU_PRESS);
          if (b.longAction != null && time - downAt >= 450) b.longAction.run();
          else b.action.run();
        }
        return;
      }
      if (mode.equals("command")) {
        NativeHud.Hit h = commandHover.release(hud.hits, x, y, time);
        if (h != null && h.rect.contains(x, y)) {
          if (h.centerUnit > 0) { centerPortrait(h.centerUnit); return; }
          if (h.diplomacy151) { sfx("button"); openDiplomacy151(); return; }
          if (h.terrainToggle) { sfx("button"); NativeBridge.command(8, NativeBridge.value(14, 0) == 0 ? 1 : 0, 0, 0, 0); return; }
          if (h.unload >= 0&&!spectating159()) { NativeBridge.command(24, h.unload, 0, 0, 0); return; }
          if (h.more) {
            hud.page++;
            return;
          }
          if (h.help != null) {
            hint = h.help;
            hintUntil = clock + 3600;
            return;
          }
          if (h.selectUnit >= 0) {
            NativeBridge.command(14, h.selectUnit, 0, 0, 0);
            return;
          }
          sfx("button");
          if (h.cancel >= 0&&!spectating159()) NativeBridge.command(7, h.cancel, 0, 0, 0);
          else if (h.fields != null) {
            if(activateCardCommand105(h))return;
            String[] f = h.fields;
            hud.gridHotkeys = desktopSettings.gridHotkeys;
            hint = f[2].equals("0") ? hud.hint(h) : "";
            hintSupplyRace = NativeHud.number(f, 15, hud.race);
            hintUntil = clock + 2400;
            { // Let the engine explain blocked commands, including energy/resources.
              int key = f[0].charAt(0);
              NativeBridge.command(2, key, key == 27 ? 41 : 0, 0, 0);
              // Apply the command's cursor state before another touch can arrive.
              renderWorld132(world, 0, clock);
            }
          }
        }
        return;
      }
      if (mode.equals("place")) {
        aim(x, y);
        if (!controls.confirmBuild) placeBuilding();
        return;
      }
      if (mode.equals("mini")) {
        mini(x, y, controls.minimapOrders && time - downAt >= controls.miniHoldMs);
        return;
      }
      if (mode.equals("box")) {
        // Native selection consumes motion before the button-up edge.
        NativeBridge.command(0, (int)(x/zoom), (int)(y/zoom), 0, 0);
        NativeBridge.command(1, 0, 1, (int)(x/zoom), (int)(y/zoom));
      }
      else if (mode.equals("tap") || mode.equals("aim")) {
        NativeBridge.command(
            4,
            (int) (x / zoom),
            (int) (y / zoom),
            controls.doubleTap && lastTapAt != 0 && time - lastTapAt < controls.doubleTapMs && Math.hypot(x - lastTapX, y - lastTapY) < 20 / physicalScale() ? 1 : 0,
            oneShotSelect || (controls.holdSelect && !targeting && time - downAt >= controls.holdMs) ? 1 : 0);
        lastTapAt = time;
        lastTapX = x;
        lastTapY = y;
      }
      if (mode.equals("box") || mode.equals("tap")) oneShotSelect = false;
      parkWorldPointer137();
    }
  }

  private void setListOffset(float value) {
    if (scrollingList.equals("map-details")) mapDetailsOffset=MapDetailsLayout.clampOffset(value,mapDetailsMaxOffset());
    else if (scrollingList.equals("missions")) missionOffset = Math.max(0, Math.min(missionMaxOffset(), value));
    else if (scrollingList.equals("rooms")) roomOffset199=RoomPicker199.clampOffset(value,nearbyGames.size());
    else if (scrollingList.equals("maps")) mapOffset=Math.max(0,Math.min(mapMaxOffset(),value));
    else if (scrollingList.equals("profiles")) profileOffset = Math.max(0, Math.min(Math.max(0, profiles.size() - 9) * 23, value));
  }

  private float currentListOffset() {
    if(scrollingList.equals("rooms"))return roomOffset199;
    return scrollingList.equals("map-details")?mapDetailsOffset:scrollingList.equals("missions")?missionOffset:scrollingList.equals("maps")?mapOffset:profileOffset;
  }

  private void advanceLists(double dt) {
    if (gesture.equals("list") || scrollingList.isEmpty() || Math.abs(listVelocity) < .012f) return;
    if (!(scrollingList.equals("map-details") && modal.equals("map-details"))
        && !(scrollingList.equals("missions") && modal.equals("missions"))
        && !(scrollingList.equals("rooms") && inRoomPicker199() && modal.isEmpty())
        && !(scrollingList.equals("maps") && page.equals("custom") && modal.isEmpty())
        && !(scrollingList.equals("profiles") && page.equals("registry") && modal.isEmpty())) {listVelocity = 0; return;}
    float before = currentListOffset();
    float decay = (float)Math.exp(-dt / 180);
    setListOffset(before + listVelocity * 180 * (1 - decay));
    float after = currentListOffset();
    listVelocity = after == before ? 0 : listVelocity * decay;
  }

  private void placeBuilding() {
    NativeBridge.command(0, placeX, placeY, 0, 0);
    NativeBridge.command(1, 1, 1, placeX, placeY);
    NativeBridge.command(1, 0, 1, placeX, placeY);
  }

  private void drawPlacementButtons(Canvas c) {
    RectF row = new RectF(logicalWidth / 2f - 107, 268, logicalWidth / 2f + 107, 296);
    if (controls.placementButtonsFollow)
      row = PlacementButtons.position(logicalWidth, placeX * zoom, placeY * zoom, zoom);
    placementButtonRow = row;
    Paint backing = new Paint(); backing.setColor(0xff040e26);
    c.drawRect(row, backing);
    // The gap owns touches without an extra visible button or inherited ink.
    add(row, () -> {}, false);
    buttons.get(buttons.size() - 1).placementButton = true;
    c.save(); c.clipRect(row.left, row.top, row.left + PlacementButtons.BUTTON, row.bottom);
    button(c, "Build", row.left, row.top, PlacementButtons.BUTTON, PlacementButtons.HEIGHT, this::placeBuilding, true);
    c.restore();
    buttons.get(buttons.size() - 1).placementButton = true;
    c.save(); c.clipRect(row.left + PlacementButtons.BUTTON + PlacementButtons.GAP, row.top, row.right, row.bottom);
    button(c, "Cancel", row.left + PlacementButtons.BUTTON + PlacementButtons.GAP, row.top,
        PlacementButtons.BUTTON, PlacementButtons.HEIGHT, () -> {
          NativeBridge.command(2, 27, 41, 0, 0);
          placement = false;
          interruptedPlacement136 = false;
        }, true);
    c.restore();
    buttons.get(buttons.size() - 1).placementButton = true;
    c.drawRect(row.left + PlacementButtons.BUTTON, row.top,
        row.left + PlacementButtons.BUTTON + PlacementButtons.GAP, row.bottom, backing);
  }

  private boolean placementButtonAt(float x, float y) {
    return placement && page.equals("game") && modal.isEmpty()
        && placementButtonRow != null && placementButtonRow.contains(x, y);
  }

  private boolean blockPlacementTouch(int action, float x, float y) {
    if (gesture.equals("placement-blocked")) {
      if (action == MotionEvent.ACTION_UP) gesture = "";
      return true;
    }
    // A placement drag keeps its target; only a fresh touch can press Build/Cancel.
    if (action == MotionEvent.ACTION_DOWN || gesture.equals("place") || gesture.equals("box")
        || gesture.equals("button") && pressed != null && pressed.placementButton
        || !placementButtonAt(x, y)) return false;
    // A gesture starting on an exposed control cannot activate it by ending
    // beneath this row. Keep consuming it even if the pointer leaves the row.
    commandHover.cancel();
    pressed = null;
    gesture = action == MotionEvent.ACTION_UP ? "" : "placement-blocked";
    return true;
  }

  private boolean blockWorldTouch113(int action, float x, float y) {
    if (gesture.equals("ui-blocked")) {
      if (action == MotionEvent.ACTION_UP) gesture = "";
      return true;
    }
    if (action == MotionEvent.ACTION_DOWN || !page.equals("game") || !modal.isEmpty()
        || !(gesture.equals("tap") || gesture.equals("box") || gesture.equals("aim"))) return false;
    // A world-owned rectangle keeps its pointer when it crosses HUD artwork.
    if (gesture.equals("box") && x >= 0 && x < logicalWidth && y >= 0 && y < 480) return false;
    if (gamepadWorld(x, y)) return false;
    NativeBridge.command(5, 0, 0, 0, 0);
    NativeBridge.command(0, -100, -100, 0, 0);
    oneShotSelect = false; lastTapAt = 0;
    gesture = action == MotionEvent.ACTION_UP ? "" : "ui-blocked";
    return true;
  }

  private float cameraBottom(float x) {
    float bottom = NativeHud.WORLD_BOTTOM;
    float scale = commandPercent / 100f;
    if (x >= logicalWidth - 144 * scale) bottom = Math.min(bottom, 480 - 126 * scale);
    if (hud != null && x >= hud.minimap.left && x <= hud.minimap.right)
      bottom = Math.min(bottom, hud.minimap.top);
    return bottom;
  }

  private void panCamera(double x, double y) {
    cameraPan.drag(x, y);
    if (cameraPan.dx != 0 || cameraPan.dy != 0)
      NativeBridge.command(3, cameraPan.dx, cameraPan.dy, 0, 0);
  }

  private void advanceCamera(double dt) {
    boolean dragging = gesture.equals("place") && placement && controls.placementScroll && NativeBridge.value(0, 0) == 2
        || gesture.equals("box") || gesture.equals("aim");
    if (!activeGame || !page.equals("game") || !modal.isEmpty() || pendingScreen != null || !dragging) {
      cameraPan.stopEdge();eudTouchScroll102.reset();
      return;
    }
    // Use the finger, not its offset preview: holding beneath the HUD keeps
    // scrolling while the preview stays in the visible world.
    double ex=EudScroll102.edgeDirection(lastX,logicalWidth,48,48);
    double ey=EudScroll102.edgeDirection(lastY,cameraBottom(lastX),48,24);
    double length=Math.hypot(ex,ey);if(length>1){ex/=length;ey/=length;}
    if(eudTouchScroll102.pan(NativeBridge.value(51,0)!=0,dt,ex,ey,zoom,controls.panSpeed)){
      cameraPan.stopEdge();panCamera(eudTouchScroll102.dx,eudTouchScroll102.dy);return;
    }
    cameraPan.edge(dt, lastX, lastY, logicalWidth, cameraBottom(lastX), zoom, controls.panSpeed);
    if (cameraPan.dx != 0 || cameraPan.dy != 0)
      NativeBridge.command(3, cameraPan.dx, cameraPan.dy, 0, 0);
  }

  private void aim(float x, float y) {
    aim(x,y,controls.placementOffset / physicalScale());
  }

  private void aim(float x, float y, float fingerOffset) {
    placement = true;
    interruptedPlacement136 = false;
    lastX = x; lastY = y;
    placeX = Math.max(0, Math.min(Math.round(logicalWidth / zoom) - 1, Math.round(x / zoom)));
    int bottom = Math.max(1, Math.round(cameraBottom(x) / zoom) - 1);
    placeY = Math.max(1, Math.min(bottom, Math.round((y - fingerOffset) / zoom)));
    NativeBridge.command(0, placeX, placeY, 0, 0);
  }

  private void mini(float x, float y, boolean right) {
    RectF r = hud.minimap;
    if (r.width() <= 0 || r.height() <= 0) return;
    int mapWidth = Math.max(1, NativeBridge.value(9, 0)) * 32,
        mapHeight = Math.max(1, NativeBridge.value(10, 0)) * 32;
    int px = Math.max(0, Math.min(mapWidth - 1, (int) ((x - r.left) / r.width() * mapWidth))),
        py = Math.max(0, Math.min(mapHeight - 1, (int) ((y - r.top) / r.height() * mapHeight)));
    NativeBridge.command(37, px, py, right ? 1 : 0, 0);
  }

  void back() {
    enqueue(
        () -> {
          if(profileEditing||modal.startsWith("profile-")){cancelProfileDialog();return;}
          if(chatEditing){closeChat();return;}
          if (pendingScreen != null) return;
          if (!modal.isEmpty()) {
            modalBack();
            return;
          }
          if (page.equals("game")) {
            String card = NativeBridge.text(0);
            cancelGesture();
            if (NativeBridge.value(0, 0) > 0 || card.startsWith("Build\t") || card.startsWith("Advanced Build\t")
                || !replayGame && NativeBridge.value(62,0)!=0) {
              NativeBridge.command(2, 27, 41, 0, 0);
              placement = false;
            } else openMenu();
          } else if (page.equals("briefing")) cancelBriefingMission140();
          else if (page.equals("results")) navigate(this::nextMission);
          else if (page.equals("movie")) finishCinematic();
          else if (page.equals("story")) nextStory();
          else if (page.equals("title")) showMain();
          else if (page.equals("campaign")) navigate(this::showRegistry);
          else if (page.equals("registry")) navigate(this::showMain);
          else if (page.equals("replays")) navigate(this::showCampaign);
          else if (page.equals("custom")) navigate(multiplayerSetup?this::showNearby:this::showCampaign);
          else if (page.equals("nearby")) navigate(scrMatch200!=null?this::joinNearby:this::showMain);
          else activity.runOnUiThread(activity::requestAppOptions);
        });
  }

  private void drawGameChat96(Canvas c){
    if(!chatEditing||hud==null||!modal.isEmpty())return;
    float width=Math.min(488,logicalWidth-24),x=(logicalWidth-width)/2f,y=276;
    panel(c,x,y,width,64);
    if(eudChatGame101()&&nearby!=null&&!nearby.closed)
      menuActionButton(c,"To: "+eudChat105.label(),x+8,y+4,148,22,this::cycleEudChat105,true);
    else uiLine(c,"Message",hud.small,x+12,y+5,(int)width-60,20,0,2);
    menuActionButton(c,"X",x+width-40,y+4,28,22,this::closeChat,true);
    int fieldWidth=(int)width-100;
    editorField198.draw(c,hud.small,chatState198,x+12,y+31,fieldWidth,24,4);
    add(new RectF(x+8,y+28,x+width-84,y+58),this::openChat,true);
    menuActionButton(c,"Send",x+width-80,y+30,68,24,this::sendChat,!chatDraft.trim().isEmpty());
  }

  private boolean soloEudChat96(){return nearby==null&&activeGame&&!replayGame&&page.equals("game")&&eudInput95!=null;}

  private boolean eudChatGame101(){return activeGame&&!replayGame&&page.equals("game")&&eudInput95!=null;}

  private final EudChat105 eudChat105=new EudChat105();
  private void cycleEudChat105(){
    if(!chatEditing||!eudChatGame101()||nearby==null||nearby.closed)return;
    int roster=NativeBridge.value(57,0);eudChat105.cycle(roster);
    NativeBridge.command(45,eudChat105.mode(),eudChat105.mask(roster),0,0);
  }
  private void openChat(){
    if(activeGame&&nearby!=null&&nearby.observing204())return;
    if(scrClient200==null&&(nearby==null||nearby.closed)&&!soloEudChat96())return;
    if(scrClient200!=null && !activeGame && (scrLobby202==null||scrLobby202.localSlot<0))return;
    if(!chatEditing){
      clearEudInput95();chatEditing=true;
      if(scrClient200==null && eudChatGame101()) {
        if(nearby!=null&&!nearby.closed){int roster=NativeBridge.value(57,0);eudChat105.validate(roster);NativeBridge.command(45,eudChat105.mode(),eudChat105.mask(roster),0,0);}
        else NativeBridge.command(42,1,0,0,0);
      }
    }
    activity.runOnUiThread(()->showTextKeyboard(chatInput));
  }
  private void showTextKeyboard(android.text.SpannableStringBuilder input){
    if(!running||!onCheckIsTextEditor()||input!=(profileEditing?profileInput:chatInput))return;
    setFocusableInTouchMode(true);requestFocus();
    if(android.text.Selection.getSelectionStart(input)<0)android.text.Selection.setSelection(input,input.length());
    keyboardWanted192=true;textSession192++;final int request=++keyboardRequestEpoch192;
    if(keyboardShow192!=null)removeCallbacks(keyboardShow192);
    keyboardShow192=()->requestKeyboard192(request,0);post(keyboardShow192);
  }
  private void requestKeyboard192(int request,int attempt){
    if(!running||request!=keyboardRequestEpoch192||!keyboardWanted192||!onCheckIsTextEditor())return;
    // IMEs are allowed to reject a view until both window and editor focus exist.
    if(getWindowToken()==null||!hasWindowFocus())return;
    requestFocus();if(!hasFocus())return;
    android.view.inputmethod.InputMethodManager ime=activity.getSystemService(android.view.inputmethod.InputMethodManager.class);
    if(ime==null)return;
    if(attempt==0)ime.restartInput(this);
    if(ime.showSoftInput(this,0)){keyboardWanted192=false;keyboardShow192=null;}
    else if(attempt<3){keyboardShow192=()->requestKeyboard192(request,attempt+1);postDelayed(keyboardShow192,80);}
  }
  @Override public void onWindowFocusChanged(boolean focused){
    super.onWindowFocusChanged(focused);
    if(focused&&keyboardWanted192){final int request=keyboardRequestEpoch192;if(keyboardShow192!=null)removeCallbacks(keyboardShow192);keyboardShow192=()->requestKeyboard192(request,0);post(keyboardShow192);}
  }
  private void hideTextKeyboard192(){
    keyboardWanted192=false;keyboardRequestEpoch192++;textInputEpoch192++;textSession192++;
    if(keyboardShow192!=null){removeCallbacks(keyboardShow192);keyboardShow192=null;}
    if(textInput192!=null){textInput192.closeConnection();textInput192=null;}
    android.view.inputmethod.InputMethodManager ime=activity.getSystemService(android.view.inputmethod.InputMethodManager.class);
    if(ime!=null)ime.hideSoftInputFromWindow(getWindowToken(),0);
  }
  private void closeChat(){
    boolean wasEditing=chatEditing;chatEditing=false;
    if(wasEditing&&scrClient200==null&&eudChatGame101())NativeBridge.command(42,0,0,0,0);
    activity.runOnUiThread(this::hideTextKeyboard192);
  }
  private void publishChatInput(){String text=RoomProtocol.chat(chatInput.toString());enqueue(()->chatDraft=text);}
  private void sendChat(){
    String text=RoomProtocol.chat(chatDraft);if(text.isEmpty()){if(page.equals("game"))closeChat();return;}
    if(text.equalsIgnoreCase("radio free zerg") && canRadio223()){
      toggleRadio223();chatDraft="";closeChat();return;
    }
    if(scrClient200!=null){
      boolean whisper=RoomMatch.privateCommand198(text);
      String error=null;
      if(!whisper && text.getBytes(java.nio.charset.StandardCharsets.UTF_8).length>(activeGame?80:119))
        error="Message is too long.";
      else if(!scrClient200.sendChat202(text))
        error=whisper?(activeGame?"Check the whisper recipient and message length.":"Whispers are available during the game."):"Could not send message.";
      if(error!=null){
        if(activeGame){commandError=PortText.text(error);commandErrorUntil=clock+3000;}else scrStatus200=error;
        return;
      }
    }
    else if(nearby!=null&&!nearby.closed&&RoomMatch.privateCommand198(text))nearby.whisper198(text);
    else if(eudChatGame101())NativeBridge.eudChat(text.getBytes(java.nio.charset.StandardCharsets.UTF_8));
    else if(nearby!=null&&!nearby.closed)nearby.say(text);
    else return;
    chatDraft="";chatState198=new EditorState198("",0,0,-1,-1,-1,-1);activity.runOnUiThread(()->{chatInput.clear();chatHistory198=new EditorState198.History();android.view.inputmethod.InputMethodManager ime=activity.getSystemService(android.view.inputmethod.InputMethodManager.class);if(ime!=null)ime.restartInput(this);});
    if(page.equals("game"))closeChat();
  }
  @Override public boolean onCheckIsTextEditor(){return chatEditing||profileEditing;}
  @Override public android.view.inputmethod.InputConnection onCreateInputConnection(android.view.inputmethod.EditorInfo info){
    if(!onCheckIsTextEditor())return null;
    final boolean nameField=profileEditing;final android.text.SpannableStringBuilder input=nameField?profileInput:chatInput;
    final int epoch=++textInputEpoch192,session=textSession192;
    final Runnable publish=()->{if(textInput192==null)return;final EditorState198 state=textInput192.snapshot();
      enqueue(()->{if(session!=textSession192)return;
        if(nameField&&profileEditing){profileDraft=state.value;profileState198=state;}
        else if(!nameField&&chatEditing){chatDraft=state.value;chatState198=state;}});};
    if(textInput192!=null)textInput192.closeConnection();
    textInput192=new NativeTextInput192(this,input,nameField?24:180,nameField,
        ()->epoch==textInputEpoch192&&session==textSession192&&(nameField?profileEditing:chatEditing&&!profileEditing),
        publish,
        ()->enqueue(()->{if(session==textSession192){if(nameField&&profileEditing)confirmProfileDialog();else if(!nameField&&chatEditing)sendChat();}}),nameField?profileHistory198:chatHistory198,info);
    publish.run();
    return textInput192;
  }

  void resetGamepadInput() { enqueue(this::resetGamepad); }

  // Physical mouse and keyboard events use held native input, never touch tap-to-order.
  private final DesktopControls desktop = new DesktopControls();
  private int desktopMouseDevice=-1,desktopKeyboardDevice=-1,desktopNativeButtons,desktopClicks=1;
  private boolean desktopMouseActive,desktopInside,desktopShift,desktopCtrl,desktopTextEditing;
  private float desktopX,desktopY,desktopLastClickX,desktopLastClickY;
  private long desktopDownAt,desktopLastClickAt;
  private String desktopPrimary="",desktopPage="",desktopModal="";
  private NativeHud.Hit desktopHudHit;
  private String desktopReturnModal="";

  void resetDesktopInput(){enqueue(()->{clearEudInput95();resetDesktop(true);});}

  private void resetDesktop(boolean hidePointer){
    eudDesktopScroll102.reset();
    if(activeGame&&!replayGame&&eudInput95!=null)eudPointer105.release(this::eudPointerEvent105);
    boolean hadDesktop=desktopMouseActive||desktopKeyboardDevice!=-1;
    int[] releasedKeys=desktop.releaseKeys();
    if(activeGame&&!replayGame&&eudInput95!=null)for(int key:releasedKeys){int vk=DesktopControls.virtualKey95(key);if(vk>=0&&!eudTouchHeld95[vk])NativeBridge.command(38,vk,0,0,0);}
    boolean hadInput=releasedKeys.length>0||desktop.buttons!=0||desktopNativeButtons!=0||desktopShift||desktopCtrl;
    desktop.releaseButtons();
    if(desktopPrimary.equals("ui")){pressed=null;gesture="";scrollingList="";listVelocity=0;}
    desktopPrimary="";desktopHudHit=null;desktopNativeButtons=0;desktopShift=desktopCtrl=false;
    desktopKeyboardDevice=-1;desktopLastClickAt=0;
    if((hadInput||hidePointer&&hadDesktop)&&activeGame)NativeBridge.command(34,0,0,0,0);
    if(hidePointer){desktopMouseActive=desktopInside=false;desktopMouseDevice=-1;updateHover(0,0,true);}
    desktopPage=page;desktopModal=modal;desktopTextEditing=profileEditing||chatEditing;
  }

  private void syncDesktopModifiers(boolean shift,boolean ctrl){
    if(!activeGame||!page.equals("game")||!modal.isEmpty())return;
    if(desktopShift!=shift){NativeBridge.command(32,shift?1:0,0,225,0);desktopShift=shift;}
    if(desktopCtrl!=ctrl){NativeBridge.command(32,ctrl?1:0,0,224,0);desktopCtrl=ctrl;}
  }

  boolean handleDesktopMotion(MotionEvent event){
    if(!DesktopControls.mouseSource(event.getSource())||event.getToolType(0)==MotionEvent.TOOL_TYPE_STYLUS)return false;
    int action=event.getActionMasked();
    if(action!=MotionEvent.ACTION_DOWN&&action!=MotionEvent.ACTION_UP&&action!=MotionEvent.ACTION_MOVE
        &&action!=MotionEvent.ACTION_HOVER_MOVE&&action!=MotionEvent.ACTION_HOVER_ENTER&&action!=MotionEvent.ACTION_HOVER_EXIT
        &&action!=MotionEvent.ACTION_BUTTON_PRESS&&action!=MotionEvent.ACTION_BUTTON_RELEASE
        &&action!=MotionEvent.ACTION_SCROLL&&action!=MotionEvent.ACTION_CANCEL)return false;
    MotionEvent copy=MotionEvent.obtain(event);
    enqueue(()->{try{desktopMotion(copy);}finally{copy.recycle();}});return true;
  }

  private void desktopMotion(MotionEvent event){
    if(padActive)resetGamepad();
    if(desktopMouseDevice!=-1&&desktopMouseDevice!=event.getDeviceId())resetDesktop(true);
    if(!desktopPage.equals(page)||!desktopModal.equals(modal)||desktopTextEditing!=(profileEditing||chatEditing))resetDesktop(false);
    desktopMouseDevice=event.getDeviceId();desktopMouseActive=true;
    int action=event.getActionMasked();
    float oldX=desktopX,oldY=desktopY;
    desktopX=lx(event.getX());desktopY=ly(event.getY());
    float pointerLeft=page.equals("game")?(sideControlsActive192()?-sideMargin192():0):FrontendViewport131.left(frontendWidth131);
    float pointerRight=page.equals("game")?logicalWidth-pointerLeft:640-pointerLeft;
    desktopInside=desktopX>=pointerLeft&&desktopX<pointerRight&&desktopY>=0&&desktopY<480&&action!=MotionEvent.ACTION_HOVER_EXIT;
    if(action==MotionEvent.ACTION_CANCEL){interruptInputNow136();return;}
    updateHover(desktopX,desktopY,!desktopInside);
    if(action==MotionEvent.ACTION_HOVER_EXIT)return; // Also sent just before a mouse press.
    if(!profileEditing&&!chatEditing)syncDesktopModifiers(desktop.shift()||(event.getMetaState()&KeyEvent.META_SHIFT_ON)!=0,desktop.ctrl()||(event.getMetaState()&KeyEvent.META_CTRL_ON)!=0);
    if(action==MotionEvent.ACTION_SCROLL){desktopWheel(event.getAxisValue(MotionEvent.AXIS_VSCROLL));return;}
    int changed=desktop.updateButtons(action,event.getButtonState(),event.getActionButton());
    int released=changed&~desktop.buttons,pressedButtons=changed&desktop.buttons;
    if(eudInput95!=null&&activeGame&&!replayGame&&page.equals("game")&&modal.isEmpty()&&!profileEditing&&!chatEditing)
      eudPointer105.physical(desktop.buttons,desktopX,desktopY,action==MotionEvent.ACTION_MOVE||action==MotionEvent.ACTION_HOVER_MOVE||action==MotionEvent.ACTION_HOVER_ENTER,this::eudPointerEvent105);
    desktopCursor();
    if((released&MotionEvent.BUTTON_PRIMARY)!=0)desktopPrimary(false,event.getEventTime());
    if((released&MotionEvent.BUTTON_SECONDARY)!=0&& (desktopNativeButtons&MotionEvent.BUTTON_SECONDARY)!=0){
      NativeBridge.command(33,0,3,1,0);desktopNativeButtons&=~MotionEvent.BUTTON_SECONDARY;
    }
    if((pressedButtons&MotionEvent.BUTTON_PRIMARY)!=0)desktopPrimary(true,event.getEventTime());
    if((pressedButtons&MotionEvent.BUTTON_SECONDARY)!=0)desktopSecondary();
    if(action==MotionEvent.ACTION_MOVE||action==MotionEvent.ACTION_HOVER_MOVE){
      if(desktopPrimary.equals("world")&&Math.hypot(desktopX-desktopLastClickX,desktopY-desktopLastClickY)>6)desktopLastClickAt=0;
      if(desktopPrimary.equals("ui"))desktopTouch(MotionEvent.ACTION_MOVE,event.getEventTime());
      else if(desktopPrimary.equals("mini"))mini(desktopX,desktopY,false);
      if(desktopSettings.middlePan&&(desktop.buttons&MotionEvent.BUTTON_TERTIARY)!=0&&!profileEditing&&!chatEditing&&activeGame&&page.equals("game")&&modal.isEmpty()&&pendingScreen==null)
        panCamera((oldX-desktopX)*desktopSettings.cameraSpeed/zoom,(oldY-desktopY)*desktopSettings.cameraSpeed/zoom);
    }
  }

  private void desktopCursor(){
    if(!activeGame||!page.equals("game")||!modal.isEmpty())return;
    // The press owns the drag until release. HUD hit testing applies only
    // when a new press starts, not to an already-held world selection.
    boolean worldDrag=desktopPrimary.equals("world");
    if(worldDrag&&!desktopInside) {
      NativeBridge.command(5,0,0,0,0);desktopNativeButtons&=~MotionEvent.BUTTON_PRIMARY;
      desktopPrimary="";desktopLastClickAt=0;worldDrag=false;
    }
    if(!profileEditing&&!chatEditing&&desktopInside&&(worldDrag||gamepadWorld(desktopX,desktopY))){
      float x=Math.max(0,Math.min(logicalWidth-1,desktopX));
      float y=Math.max(0,Math.min((worldDrag?480:cameraBottom(x))-1,desktopY));
      NativeBridge.command(0,(int)(x/zoom),(int)(y/zoom),0,0);
    }else parkWorldPointer137();
  }

  private void desktopPrimary(boolean down,long now){
    if(down){
      syncSelectionOcclusion113(true);
      if(!desktopInside||pendingScreen!=null)return;
      desktopDownAt=now;desktopPage=page;desktopModal=modal;
      if(!profileEditing&&!chatEditing&&gamepadWorld(desktopX,desktopY)){
        desktopPrimary="world";
        int clicks=desktopLastClickAt>0&&now-desktopLastClickAt<=300&&Math.hypot(desktopX-desktopLastClickX,desktopY-desktopLastClickY)<=6?2:1;
        desktopLastClickAt=clicks==2?0:now;desktopLastClickX=desktopX;desktopLastClickY=desktopY;
        desktopClicks=clicks;NativeBridge.command(33,1,1,clicks,0);desktopNativeButtons|=MotionEvent.BUTTON_PRIMARY;
      }else{
        desktopLastClickAt=0;
        boolean ui=false;for(Button button:buttons)if(button.rect.contains(desktopX,desktopY)){ui=true;break;}
        if(!ui&&(profileEditing||chatEditing)){desktopPrimary="";return;}
        if(!ui&&activeGame&&page.equals("game")&&modal.isEmpty()&&hud!=null){
          if(hud.minimap.contains(desktopX,desktopY)){desktopPrimary="mini";mini(desktopX,desktopY,false);return;}
          desktopHudHit=hud.hit(desktopX,desktopY);
          if(desktopHudHit!=null){desktopPrimary="hud";return;}
          // Blank console area cannot issue battlefield orders.
          desktopPrimary="";return;
        }
        desktopPrimary="ui";desktopTouch(MotionEvent.ACTION_DOWN,now);
      }
    }else{
      if(desktopPrimary.equals("world")&&(desktopNativeButtons&MotionEvent.BUTTON_PRIMARY)!=0){
        NativeBridge.command(33,0,1,desktopClicks,0);desktopNativeButtons&=~MotionEvent.BUTTON_PRIMARY;
      }else if(desktopPrimary.equals("ui"))desktopTouch(MotionEvent.ACTION_UP,now);
      else if(desktopPrimary.equals("hud")&&desktopHudHit!=null&&desktopHudHit.rect.contains(desktopX,desktopY))activateDesktopHud(desktopHudHit);
      desktopPrimary="";desktopHudHit=null;
    }
  }

  private void desktopSecondary(){
    if(profileEditing||chatEditing||!desktopInside||!activeGame||!page.equals("game")||!modal.isEmpty()||pendingScreen!=null)return;
    String card=NativeBridge.text(0);
    if(DesktopControls.targetingCursor(NativeBridge.value(0,0))||card.startsWith("Build\t")||card.startsWith("Advanced Build\t")||placement){
      NativeBridge.command(2,27,41,0,0);placement=false;commandHover.cancel();return;
    }
    if(hud!=null&&hud.minimap.contains(desktopX,desktopY)){mini(desktopX,desktopY,true);return;}
    if(gamepadWorld(desktopX,desktopY)){
      NativeBridge.command(33,1,3,1,0);desktopNativeButtons|=MotionEvent.BUTTON_SECONDARY;
    }
  }

  private void centerPortrait(int unit) {
    cameraPan.reset();eudDesktopScroll102.reset();eudTouchScroll102.reset();eudPadScroll102.reset();
    NativeBridge.command(36,unit,0,0,0);
  }

  private void activateDesktopHud(NativeHud.Hit hit){
    if(hit.centerUnit>0){centerPortrait(hit.centerUnit);return;}
    if(hit.diplomacy151){sfx("button");openDiplomacy151();return;}
    if(hit.terrainToggle){sfx("button");NativeBridge.command(8,NativeBridge.value(14,0)==0?1:0,0,0,0);return;}
    if(hit.unload>=0&&!spectating159()){NativeBridge.command(24,hit.unload,0,0,0);return;}
    if(hit.more){hud.page++;return;}
    if(hit.help!=null){hint=hit.help;hintUntil=clock+3600;return;}
    if(hit.selectUnit>=0){NativeBridge.command(14,hit.selectUnit,0,0,0);return;}
    sfx("button");
    if(hit.cancel>=0&&!spectating159())NativeBridge.command(7,hit.cancel,0,0,0);
    else if(hit.fields!=null){
      if(activateCardCommand105(hit))return;
      String[] f=hit.fields;
      hud.gridHotkeys=desktopSettings.gridHotkeys;
      hint=f[2].equals("0")?hud.hint(hit):"";
      hintSupplyRace=NativeHud.number(f,15,hud.race);hintUntil=clock+2400;
      int key=f[0].charAt(0);NativeBridge.command(2,key,key==27?41:0,0,0);renderWorld132(world,0,clock);
    }
  }

  private void desktopTouch(int action,long now){
    float scale=physicalScale();
    MotionEvent event=MotionEvent.obtain(desktopDownAt,now,action,
        desktopX*scale+(physicalWidth-logicalWidth*scale)/2,desktopY*scale+(physicalHeight-480*scale)/2,0);
    try{touch(event);}finally{event.recycle();}
  }

  private void desktopWheel(float amount){
    if(!desktopInside||pendingScreen!=null||amount==0)return;
    listVelocity=0;
    if(modal.equals("map-details")&&new MapDetailsLayout(logicalWidth).panel.contains(desktopX,desktopY))scrollMapDetails(-amount*mapDetailsLineHeight*3);
    else if(modal.equals("missions")&&missionViewport.contains(desktopX,desktopY))missionOffset=Math.max(0,Math.min(missionMaxOffset(),missionOffset-amount*57));
    else if(modal.isEmpty()&&page.equals("custom")&&mapViewport.contains(desktopX,desktopY))mapOffset=Math.max(0,Math.min(mapMaxOffset(),mapOffset-amount*66));
    else if(modal.isEmpty()&&inRoomPicker199()&&RoomPicker199.contains(desktopX,desktopY))roomOffset199=RoomPicker199.clampOffset(roomOffset199-amount*RoomPicker199.ROW*3,nearbyGames.size());
    else if(modal.isEmpty()&&page.equals("replays")&&replayListBounds().contains(desktopX,desktopY))replayOffset=Math.max(0,Math.min(replayMaxOffset(),replayOffset-amount*66));
    else if(modal.isEmpty()&&page.equals("registry")&&profileViewport.contains(desktopX,desktopY))profileOffset=Math.max(0,Math.min(Math.max(0,profiles.size()-9)*23,profileOffset-amount*69));
    else if(modal.isEmpty()&&page.equals("briefing")&&glue!=null){
      NativeArt.Widget box=glue.layout.get(65526);
      if(box!=null&&box.rect().contains(desktopX,desktopY)){briefManual=Math.max(0,Math.min(briefScrollLimit(box),briefScroll-amount*57));briefScroll=briefManual;briefManualUntil=clock+2500;}
    }else if(desktopSettings.wheelZoom&&!profileEditing&&!chatEditing&&gamepadWorld(desktopX,desktopY)&&desktop.buttons==0){
      float next=zoomRange.limit(zoom+amount*.1f);
      if(next!=zoom){
        zoomAt(next, desktopX, desktopY, 0, 0);
        saveSettings();
        desktopCursor();
      }
    }
  }

  boolean handleDesktopKey(KeyEvent event){
    if(DesktopControls.mouseBack(event))return true;
    if(!DesktopControls.keyboard(event)||profileEditing||chatEditing)return false;
    int key=event.getKeyCode(),symbol=DesktopControls.symbol(key,event.getUnicodeChar());
    if(event.getAction()!=KeyEvent.ACTION_DOWN&&event.getAction()!=KeyEvent.ACTION_UP)return false;
    if(symbol==0&&!(eudInput95!=null&&DesktopControls.virtualKey95(key)>=0)&&!DesktopControls.modifierKey(key)&&!DesktopControls.cameraKey(key)&&key!=KeyEvent.KEYCODE_F10&&!(key==KeyEvent.KEYCODE_BREAK&&scrClient200!=null)&&!(modal.equals("map-details")&&mapDetailsScrollKey(key)))return false;
    final boolean down=event.getAction()==KeyEvent.ACTION_DOWN,shift=event.isShiftPressed(),ctrl=event.isCtrlPressed();
    final int repeat=event.getRepeatCount(),device=event.getDeviceId();
    enqueue(()->desktopKey(key,symbol,down,repeat,device,shift,ctrl));return true;
  }

  private void desktopKey(int key,int symbol,boolean down,int repeat,int device,boolean shift,boolean ctrl){
    if(pendingScreen!=null){resetDesktop(false);return;}
    if(profileEditing||chatEditing){resetDesktop(false);return;}
    if(!desktopPage.equals(page)||!desktopModal.equals(modal)||desktopTextEditing!=(profileEditing||chatEditing))resetDesktop(false);
    if(desktopKeyboardDevice!=-1&&desktopKeyboardDevice!=device)resetDesktop(false);
    desktopKeyboardDevice=device;
    if(modal.equals("map-details")&&mapDetailsScrollKey(key)) {
      desktop.key(key,down,repeat);
      if(down) {
        float height=new MapDetailsLayout(logicalWidth).description.height();
        if(key==KeyEvent.KEYCODE_MOVE_HOME)scrollMapDetails(-mapDetailsMaxOffset());
        else if(key==KeyEvent.KEYCODE_MOVE_END)scrollMapDetails(mapDetailsMaxOffset());
        else scrollMapDetails(key==KeyEvent.KEYCODE_DPAD_UP?-mapDetailsLineHeight*3:key==KeyEvent.KEYCODE_DPAD_DOWN?mapDetailsLineHeight*3:key==KeyEvent.KEYCODE_PAGE_UP?-height+mapDetailsLineHeight:height-mapDetailsLineHeight);
      }
      return;
    }
    if(!desktop.key(key,down,repeat))return;
    if(eudInput95!=null&&!replayGame&&activeGame&&page.equals("game")&&(modal.isEmpty()||modal.equals("eud-keys"))) {
      int virtualKey=DesktopControls.virtualKey95(key);
      if(virtualKey>=0) {
        boolean held=down;
        if(virtualKey==16)held=desktop.shift();
        else if(virtualKey==17)held=desktop.ctrl();
        else if(virtualKey==18)held=desktop.held(KeyEvent.KEYCODE_ALT_LEFT)||desktop.held(KeyEvent.KEYCODE_ALT_RIGHT);
        NativeBridge.command(38,virtualKey,held||eudTouchHeld95[virtualKey]?1:0,0,0);
        if(modal.equals("eud-keys")){if(down){modal="";desktopModal="";buttons.clear();}return;}
      }
    }
    // Canonical modifier state also accepts mouse/key metadata when Android omitted a modifier edge.
    boolean modifier=DesktopControls.modifierKey(key);
    syncDesktopModifiers(desktop.shift()||(!modifier&&shift),desktop.ctrl()||(!modifier&&ctrl));
    if(modifier||DesktopControls.cameraKey(key))return;
    if(key==KeyEvent.KEYCODE_A&&(desktop.held(KeyEvent.KEYCODE_ALT_LEFT)||desktop.held(KeyEvent.KEYCODE_ALT_RIGHT))&&activeGame&&page.equals("game")&&modal.isEmpty()){if(down)openDiplomacy151();return;}
    if(key==KeyEvent.KEYCODE_BREAK && scrClient200!=null && activeGame && page.equals("game")){if(down && repeat==0)togglePcPause202();return;}
    if(key==KeyEvent.KEYCODE_F10){if(down&&activeGame&&page.equals("game")){resetDesktop(false);if(modal.isEmpty())openMenu();else modalBack();}return;}
    if(down&&replayBrowserKey160(symbol))return;
    if(key==KeyEvent.KEYCODE_ESCAPE&&(!activeGame||!page.equals("game")||!modal.isEmpty())){if(down){resetDesktop(false);back();}return;}
    if(symbol==13){if(down&&modal.equals("map-error")){resetDesktop(false);closeMapError161();}else if(down&&modal.equals("campaign-advisory153")){resetDesktop(false);answerCampaign153(true);}else if(down&&modal.equals("map-options113")){resetDesktop(false);closeMapOptions113();}else if(down&&modal.equals("map-delete113")){return;}else if(down&&modal.equals("match-options")){resetDesktop(false);closeMatchOptions113();}else if(down&&(modal.equals("eud-options")||modal.equals("map-text-language"))){resetDesktop(false);closeEudOptions107();}else if(down&&modal.equals("map-import")){resetDesktop(false);closeMapImport();}else if(down&&modal.equals("map-details")){resetDesktop(false);closeMapDetails();}else if(down&&activeGame&&page.equals("game")&&modal.isEmpty()){resetDesktop(false);openChat();}return;}
    if(!activeGame||!page.equals("game")||!modal.isEmpty()){
      if(down&&!ctrl&&!desktop.ctrl())desktopMenuCommand(symbol);
      return;
    }
    if(localObserver159()){
      if(symbol==9||symbol==32||symbol==27)NativeBridge.command(32,down?1:0,symbol,DesktopControls.scanCode(key),0);
      else if(down&&!ctrl&&!desktop.ctrl())desktopMenuCommand(symbol);
      return;
    }
    if(replayGame){
      // Replay inspection keeps its native terrain/alert/cancel keys. Only the
      // visible playback buttons consume letter shortcuts; grid orders stay off.
      if(down&&!ctrl&&!desktop.ctrl()&&replayMapHotkey105(symbol))return;
      if(down&&!ctrl&&!desktop.ctrl()&&(symbol=='+'||symbol=='='||symbol=='-'))NativeBridge.command(41,symbol=='-'?2:1,0,0,0);
      else if(symbol==9||symbol==32||symbol==27)NativeBridge.command(32,down?1:0,symbol,DesktopControls.scanCode(key),0);
      else if(down&&!ctrl&&!desktop.ctrl())desktopMenuCommand(symbol);
      return;
    }
    if(activeGame&&page.equals("game")&&modal.isEmpty()){
      if(desktopSettings.gridHotkeys&&symbol>='a'&&symbol<='z'){
        if(down)desktopGridCommand(symbol);
        return; // Never fall back to an original letter, including on key-up.
      }
      NativeBridge.command(32,down?1:0,symbol,DesktopControls.scanCode(key),0);
    }
  }

  private static boolean mapDetailsScrollKey(int key) {
    return key==KeyEvent.KEYCODE_DPAD_UP||key==KeyEvent.KEYCODE_DPAD_DOWN||key==KeyEvent.KEYCODE_PAGE_UP||key==KeyEvent.KEYCODE_PAGE_DOWN||key==KeyEvent.KEYCODE_MOVE_HOME||key==KeyEvent.KEYCODE_MOVE_END;
  }

  private void desktopMenuCommand(int symbol){
    if(pendingScreen!=null||profileEditing||chatEditing||activeGame&&page.equals("game")&&modal.isEmpty()&&!replayGame)return;
    Button match=null;
    for(Button button:buttons){
      if(!button.enabled||button.action==null||button.key==0||button.key!=symbol
          ||!page.equals(button.page)||!modal.equals(button.modal))continue;
      if(match!=null)return; // An ambiguous caption must never invoke the wrong action.
      match=button;
    }
    if(match==null)return;
    // Actions can change the page or dialog before another render. No previous
    // screen's key binding remains active in that interval, even after returning.
    buttons.clear();pressed=null;
    sfx("button");match.action.run();
  }

  private void advanceDesktop(double milliseconds){
    if(!desktopPage.equals(page)||!desktopModal.equals(modal)||desktopTextEditing!=(profileEditing||chatEditing)){resetDesktop(false);return;}
    if(profileEditing||chatEditing)return;
    if(desktopMouseDevice>=0&&InputDevice.getDevice(desktopMouseDevice)==null
        ||desktopKeyboardDevice>=0&&InputDevice.getDevice(desktopKeyboardDevice)==null){resetDesktop(true);return;}
    if(!activeGame||!page.equals("game")||!modal.isEmpty()||pendingScreen!=null){eudDesktopScroll102.reset();return;}
    double dt=Math.max(0,Math.min(100,milliseconds))/1000.;
    int x=desktopSettings.arrowPan?desktop.cameraX():0,y=desktopSettings.arrowPan?desktop.cameraY():0;
    if(desktopSettings.edgeScroll&&desktopMouseActive&&desktopInside&&!desktopPrimary.equals("ui")&&!desktopPrimary.equals("mini")&&!desktopPrimary.equals("hud")&&(desktop.buttons&MotionEvent.BUTTON_TERTIARY)==0){
      if(desktopX<6)x--;else if(desktopX>=logicalWidth-6)x++;
      if(desktopY<6)y--;else if(desktopY>=474)y++;
    }
    if(eudDesktopScroll102.pan(NativeBridge.value(51,0)!=0,milliseconds,x,y,zoom,desktopSettings.cameraSpeed))
      panCamera(eudDesktopScroll102.dx,eudDesktopScroll102.dy);
    else if(x!=0||y!=0)panCamera(Math.max(-1,Math.min(1,x))*480*desktopSettings.cameraSpeed*dt/zoom,Math.max(-1,Math.min(1,y))*480*desktopSettings.cameraSpeed*dt/zoom);
    if(desktopMouseActive)desktopCursor();
  }

  @Override public PointerIcon onResolvePointerIcon(MotionEvent event,int pointerIndex){
    if(DesktopControls.mouseSource(event.getSource()))return PointerIcon.getSystemIcon(getContext(),PointerIcon.TYPE_NULL);
    return super.onResolvePointerIcon(event,pointerIndex);
  }

  @Override public boolean onKeyUp(int key,KeyEvent event){return profileEditing||chatEditing||handleDesktopKey(event)||super.onKeyUp(key,event);}

  private void desktopGridCommand(int symbol){
    int slot=DesktopSettings.gridSlot(symbol);
    if(slot<0||hud==null||spectating159()||!activeGame||!page.equals("game")||!modal.isEmpty()||pendingScreen!=null)return;
    // The menu may have just closed before the next tick updates native pause state.
    NativeBridge.command(6,0,0,0,0);
    // Apply earlier selection/submenu events before resolving the currently displayed slot.
    renderWorld132(world,0,clock);
    hud.gridHotkeys=true;
    NativeHud.Hit hit=hud.commandHitForSlot(slot,NativeBridge.text(0),NativeBridge.value(1,0));
    if(hit==null)return;
    if(hit.more){hud.page++;return;}
    if(cancelLocalCommand191(hit))return;
    String[] fields=hit.fields;
    if(fields==null||fields.length<3)return;
    if(fields.length>=18){
      try{NativeBridge.command(35,Integer.parseInt(fields[16]),Integer.parseInt(fields[17]),0,0);}
      catch(NumberFormatException ignored){} // An invalid/stale command never invokes a different hotkey.
    }
  }

  void openDesktopSettings(){
    enqueue(()->{
      if(!activeGame||!page.equals("game")||modal.equals("control-desktop"))return;
      resetDesktop(false);resetGamepad();cancelGesture();
      desktopReturnModal=modal;modal="control-desktop";
    });
  }

  private void desktopSettingsBack(){
    resetDesktop(false);modal=desktopReturnModal;desktopReturnModal="";
  }

  private void changeDesktop(Runnable update){
    resetDesktop(false);update.run();desktopSettings.save(prefs);
    if(hud!=null)hud.gridHotkeys=desktopSettings.gridHotkeys;
    hint="";hintUntil=0;
  }

  private void desktopToggle(Canvas c,String label,boolean on,float x,float y,Runnable action){
    paint.setColor(0xff040e26);c.drawRect(x,y+4,x+14,y+18,paint);
    paint.setColor(on?0xffd1be56:0xff6282bc);paint.setStyle(Paint.Style.STROKE);
    c.drawRect(x,y+4,x+14,y+18,paint);
    if(on){paint.setStrokeWidth(2);c.drawLine(x+3,y+11,x+6,y+15,paint);c.drawLine(x+6,y+15,x+12,y+7,paint);paint.setStrokeWidth(1);}
    paint.setStyle(Paint.Style.FILL);
    gamepadLine(c,label,x+22,y,242,25,0,2);
    add(new RectF(x-4,y-2,x+266,y+28),()->changeDesktop(action),true);
  }

  private boolean drawDesktopSettings(Canvas c){
    if(!modal.equals("control-desktop"))return false;
    float x=(logicalWidth-604)/2f,y=72;
    dimBackground134(c, 0x80000000);panel(c,x,y,604,304);
    text(c,"Mouse & keyboard",x+12,y+10,580,1,2);
    gamepadLine(c,"Command hotkeys",x+22,y+48,160,28,0,2);
    radio(c,"Original",!desktopSettings.gridHotkeys,x+190,y+48,120,
        ()->changeDesktop(()->desktopSettings.gridHotkeys=false));
    radio(c,"Grid (QWE/ASD/ZXC)",desktopSettings.gridHotkeys,x+318,y+48,264,
        ()->changeDesktop(()->desktopSettings.gridHotkeys=true));
    desktopToggle(c,"Mouse edge scrolling",desktopSettings.edgeScroll,x+22,y+102,()->desktopSettings.edgeScroll=!desktopSettings.edgeScroll);
    desktopToggle(c,"Mouse wheel zoom",desktopSettings.wheelZoom,x+318,y+102,()->desktopSettings.wheelZoom=!desktopSettings.wheelZoom);
    desktopToggle(c,"Middle-button camera drag",desktopSettings.middlePan,x+22,y+154,()->desktopSettings.middlePan=!desktopSettings.middlePan);
    desktopToggle(c,"Arrow-key camera",desktopSettings.arrowPan,x+318,y+154,()->desktopSettings.arrowPan=!desktopSettings.arrowPan);
    gamepadSlider(c,"Camera speed",Math.round(desktopSettings.cameraSpeed*100),25,250,x+22,y+206,
        value->{desktopSettings.cameraSpeed=value/100f;desktopSettings.save(prefs);});
    gamepadOption(c,"Previous",null,x+194,y+254,216,28,false,this::desktopSettingsBack);return true;
  }

  private void desktopGuideHeading(Canvas c,String title,float x,float y){
    String label=PortText.text(title)+":";
    // Thicken the original bitmap glyphs by one pixel, keeping their native style.
    body(c,label,x,y,559,16);
    body(c,label,x+1,y,559,16);
  }

  private void drawDesktopGuide(Canvas c,float x,float y){
    desktopGuideHeading(c,"Mouse",x,y);
    body(c,DesktopGuide.MOUSE_GUIDE,x,y+16,560,80);
    // One full text line separates the two sections.
    desktopGuideHeading(c,"Keyboard",x,y+112);
    body(c,DesktopGuide.KEYBOARD_GUIDE,x,y+128,560,96);
  }

  void reloadGamepadSettings() { enqueue(()->{resetGamepad();gamepad.load(prefs);}); }

  boolean handleGamepadMotion(MotionEvent event) {
    if(!gamepad.enabled||!GamepadControls.source(event.getSource())||event.getActionMasked()!=MotionEvent.ACTION_MOVE)return false;
    MotionEvent copy=MotionEvent.obtain(event);
    enqueue(()->{try{
      activateGamepad(copy.getDeviceId());
      float lx=gamepad.axis(copy,MotionEvent.AXIS_X),ly=gamepad.axis(copy,MotionEvent.AXIS_Y);
      float rx=gamepad.axis(copy,MotionEvent.AXIS_Z),ry=gamepad.axis(copy,MotionEvent.AXIS_RZ);
      // Some controllers report the right stick as RX/RY instead of Z/RZ.
      InputDevice device=copy.getDevice();
      if(device!=null&&device.getMotionRange(MotionEvent.AXIS_Z,copy.getSource())==null){
        rx=gamepad.axis(copy,MotionEvent.AXIS_RX);ry=gamepad.axis(copy,MotionEvent.AXIS_RY);
      }
      padPointerX=gamepad.swapSticks?rx:lx;padPointerY=gamepad.swapSticks?ry:ly;
      padCameraX=gamepad.swapSticks?lx:rx;padCameraY=gamepad.swapSticks?ly:ry;
      padHatX=copy.getAxisValue(MotionEvent.AXIS_HAT_X);padHatY=copy.getAxisValue(MotionEvent.AXIS_HAT_Y);
      navigateGamepadSelection();
      gamepadButton(KeyEvent.KEYCODE_BUTTON_L2,Math.max(copy.getAxisValue(MotionEvent.AXIS_LTRIGGER),copy.getAxisValue(MotionEvent.AXIS_BRAKE))>.5f,2);
      gamepadButton(KeyEvent.KEYCODE_BUTTON_R2,Math.max(copy.getAxisValue(MotionEvent.AXIS_RTRIGGER),copy.getAxisValue(MotionEvent.AXIS_GAS))>.5f,2);
    }finally{copy.recycle();}});
    return true;
  }

  boolean handleGamepadKey(KeyEvent event) {
    int key=event.getKeyCode();
    InputDevice deviceInfo=event.getDevice();
    boolean controller=GamepadControls.source(event.getSource())
        ||deviceInfo!=null&&GamepadControls.source(deviceInfo.getSources());
    if(!gamepad.enabled||!controller||(!GamepadControls.button(key)&&!gamepadDirection(key)))return false;
    if(event.getAction()!=KeyEvent.ACTION_DOWN&&event.getAction()!=KeyEvent.ACTION_UP)return false;
    if(event.getRepeatCount()!=0)return true;
    final boolean down=event.getAction()==KeyEvent.ACTION_DOWN;final int device=event.getDeviceId();
    enqueue(()->{activateGamepad(device);gamepadButton(key,down,1);});
    return true;
  }

  @Override public boolean onGenericMotionEvent(MotionEvent event) {
    return handleDesktopMotion(event)||handleGamepadMotion(event)||super.onGenericMotionEvent(event);
  }

  private static boolean gamepadDirection(int key) {
    return key==KeyEvent.KEYCODE_DPAD_LEFT||key==KeyEvent.KEYCODE_DPAD_RIGHT
        ||key==KeyEvent.KEYCODE_DPAD_UP||key==KeyEvent.KEYCODE_DPAD_DOWN;
  }

  private void activateGamepad(int device) {
    resetDesktop(true);
    if(padDevice!=device)resetGamepad();
    padDevice=device;padActive=true;
    padX=GamepadControls.limit(padX,logicalWidth);padY=GamepadControls.limit(padY,480);
  }

  private boolean gamepadActionHeld(int action) {
    for(int key:gamepadHeld.keySet())if(gamepad.action(key)==action)return true;
    return false;
  }

  private void gamepadButton(int key,boolean down,int source) {
    int action=gamepad.action(key),before=gamepadHeld.containsKey(key)?gamepadHeld.get(key):0;
    boolean heldBefore=gamepadActionHeld(action);
    int after=down?before|source:before&~source;
    if(after==0)gamepadHeld.remove(key);else gamepadHeld.put(key,after);
    boolean heldAfter=gamepadActionHeld(action);
    padPrecision=gamepadActionHeld(GamepadControls.PRECISION);
    if(down&&before==0&&(gamepadDirection(key)||action!=GamepadControls.CLICK&&action!=GamepadControls.PRECISION))padClicks143.reset();
    if(gamepadDirection(key)){navigateGamepadSelection();return;}
    if(action==GamepadControls.NONE||action==GamepadControls.PRECISION)return;
    if(action==GamepadControls.CLICK){if(heldBefore!=heldAfter)gamepadClick(heldAfter);return;}
    if(!down||before!=0||after==0)return;
    if(padOverlay.wheel){
      if(action==GamepadControls.CANCEL||action==GamepadControls.COMMAND_WHEEL){
        if(action==GamepadControls.CANCEL && gamepadInMatch()){
          String card=NativeBridge.text(0);
          if(card.startsWith("Build\t")||card.startsWith("Advanced Build\t")||NativeBridge.value(0,0)==2){
            NativeBridge.command(2,27,41,0,0);
            placement=interruptedPlacement136=padWheelPlacement=false;
          }
        }
        padOverlay.closeWheel();
        return;
      }
      if(action!=GamepadControls.MENU)return;
      padOverlay.closeWheel();
    }
    if(action==GamepadControls.CANCEL && padOverlay.focusedUnit()>=0){padOverlay.clearFocus();return;}
    padOverlay.clearFocus();
    if(action==GamepadControls.CANCEL){back();return;}
    if(action==GamepadControls.MENU){
      resetGamepadDrag();if(modal.startsWith("gamepad")){gamepadSettingsBack();return;}
      if(page.equals("game")){if(modal.isEmpty())openMenu();else modal="";}
      return;
    }
    if(!activeGame||!page.equals("game")||!modal.isEmpty()||pendingScreen!=null)return;
    if(action==GamepadControls.CENTER_LOCK){
      resetGamepadDrag();
      padOverlay.centered=!padOverlay.centered;
      if(padOverlay.centered){padX=logicalWidth*.5f;padY=240;}
      return;
    }
    if(action==GamepadControls.COMMAND_WHEEL){
      if(!spectating159()&&hud!=null){
        resetGamepadDrag();
        renderWorld132(world,0,clock);
        padOverlay.openWheel(hud.currentCommands(NativeBridge.text(0),NativeBridge.value(1,0)),
            NativeBridge.value(40,0),padCameraX,padCameraY);
      }
      return;
    }
    if(localObserver159()&&action!=GamepadControls.ZOOM_IN&&action!=GamepadControls.ZOOM_OUT)return;
    if(action==GamepadControls.ORDER){
      if(hud!=null&&hud.minimap.contains(padX,padY))mini(padX,padY,true);
      else if(gamepadWorld(padX,padY)){
        NativeBridge.command(0,(int)(padX/zoom),(int)(padY/zoom),0,0);
        NativeBridge.command(1,1,3,(int)(padX/zoom),(int)(padY/zoom));
        NativeBridge.command(1,0,3,(int)(padX/zoom),(int)(padY/zoom));
      }
    }else if(action==GamepadControls.ATTACK||action==GamepadControls.STOP||action==GamepadControls.HOLD||action==GamepadControls.LARVAE){
      int keyChar=action==GamepadControls.ATTACK?'a':action==GamepadControls.STOP?'s':action==GamepadControls.HOLD?'h':'s';
      // Larva hotkey is only sent while a Hatchery/Lair/Hive is selected.
      int type=NativeBridge.value(1,0);
      if(action!=GamepadControls.LARVAE||(type>=131&&type<=133))NativeBridge.command(2,keyChar,0,0,0);
    }else if(action==GamepadControls.PREVIOUS_GROUP||action==GamepadControls.NEXT_GROUP){
      padGroup=GamepadControls.nextGroup(padGroup,action==GamepadControls.NEXT_GROUP?1:-1);
      hint="Control group "+padGroup;hintUntil=clock+1800;
    }else if(action==GamepadControls.RECALL_GROUP||action==GamepadControls.ASSIGN_GROUP){
      controlGroup(padGroup,action==GamepadControls.ASSIGN_GROUP);
    }else if(action==GamepadControls.ZOOM_IN||action==GamepadControls.ZOOM_OUT){
      float next=zoomRange.limit(zoom+(action==GamepadControls.ZOOM_IN?.25f:-.25f));
      if(next==zoom)return;
      resetGamepadDrag();zoom=next;
      resizeWorld();saveSettings();
    }
  }

  private int[] selectionMask113;
  private NativeHud selectionMaskHud113;
  private void syncSelectionOcclusion113(boolean force) {
    if(!activeGame||!page.equals("game")||hud==null){selectionMask113=null;selectionMaskHud113=null;lowerSelectionRect149=null;lowerSelectionHud149=null;return;}
    if(!modal.isEmpty())return;
    List<RectF> areas=hud.selectionOcclusion113(logicalWidth);
    for(Button button:buttons)if(button.rect.right>0&&button.rect.left<logicalWidth)areas.add(button.rect);
    int[] mask=new int[areas.size()*4];int n=0;
    for(RectF area:areas) {
      mask[n++]=(int)Math.floor(area.left/zoom);mask[n++]=(int)Math.floor(area.top/zoom);
      mask[n++]=(int)Math.ceil(area.right/zoom);mask[n++]=(int)Math.ceil(area.bottom/zoom);
    }
    if(!force&&selectionMaskHud113==hud&&Arrays.equals(selectionMask113,mask))return;
    selectionMask113=mask;selectionMaskHud113=hud;NativeBridge.command(46,0,0,0,0);
    for(int i=0;i<mask.length;i+=4)NativeBridge.command(47,mask[i],mask[i+1],mask[i+2],mask[i+3]);
  }

  private boolean gamepadWorld(float x,float y) {
    if(!activeGame||!page.equals("game")||!modal.isEmpty()||hud==null||hud.blocksWorld113(x,y,logicalWidth))return false;
    if(hud.hit(x,y)!=null)return false;
    for(Button button:buttons)if(button.rect.contains(x,y))return false;
    return true;
  }

  private boolean gamepadInMatch() {
    return activeGame && page.equals("game") && modal.isEmpty() && pendingScreen==null
        && !profileEditing && !chatEditing && hud!=null;
  }

  private float padDirection(int negative, int positive, float hat) {
    float keys=(gamepadHeld.containsKey(positive)?1:0)-(gamepadHeld.containsKey(negative)?1:0);
    return keys==0?hat:keys;
  }

  private boolean navigateGamepadSelection() {
    if(!gamepad.dpadSelection||!gamepadInMatch()||padOverlay.wheel||padNativeDrag||padTouchDrag)return false;
    float x=padDirection(KeyEvent.KEYCODE_DPAD_LEFT,KeyEvent.KEYCODE_DPAD_RIGHT,padHatX);
    float y=padDirection(KeyEvent.KEYCODE_DPAD_UP,KeyEvent.KEYCODE_DPAD_DOWN,padHatY);
    return padOverlay.navigate(hud,x,y);
  }

  private void activateGamepadWheel() {
    if(!gamepadInMatch()||spectating159()){
      padOverlay.closeWheel();
      return;
    }
    renderWorld132(world,0,clock);
    if(!padOverlay.sameSelection(NativeBridge.value(40,0))){
      padOverlay.closeWheel();
      return;
    }
    // Input events can arrive between rendered frames. Use the latest camera-stick direction.
    padOverlay.aimWheel(padCameraX,padCameraY);
    NativeHud.Hit shown=padOverlay.highlighted();
    if(shown==null)return;
    String card=NativeBridge.text(0);
    NativeHud.Hit hit=hud.commandHitForSlot(shown.slot,card,NativeBridge.value(1,0));
    if(!GamepadOverlay.sameCommand(shown,hit)){padOverlay.nextPage();return;}
    if(hit.more){hud.page++;padOverlay.nextPage();return;}
    if(cancelLocalCommand191(hit)){padOverlay.closeWheel();return;}
    String[] f=hit.fields;
    int row=NativeHud.number(f,16,-1),token=NativeHud.number(f,17,-1);
    if(row<0||token<=0)return;
    NativeBridge.command(35,row,token,0,0);
    renderWorld132(world,0,clock);
    if(f[2].equals("0")){
      hint=hud.hint(hit);hintSupplyRace=NativeHud.number(f,15,hud.race);hintUntil=clock+2400;
      return;
    }
    String next=NativeBridge.text(0);
    boolean submenu=next.startsWith("Build\t")||next.startsWith("Advanced Build\t");
    // Authored menu buttons can replace the entire card without changing its title.
    int cursor=NativeBridge.value(0,0);
    padWheelPlacement=cursor==2;
    if(!DesktopControls.targetingCursor(cursor) &&
        (submenu||NativeHud.number(f,18,-1)>=0&&!next.equals(card)))padOverlay.nextPage();
    else padOverlay.closeWheel();
  }

  private boolean gamepadOverlayClick(boolean down) {
    if(!down) {
      boolean handled=padOverlayClick;
      padOverlayClick=false;
      return handled;
    }
    if(!gamepadInMatch())return false;
    if(padOverlay.wheel) {
      padOverlayClick=true;
      padClicks143.reset();
      activateGamepadWheel();
      return true;
    }
    if(padWheelPlacement){
      if(NativeBridge.value(0,0)!=2)padWheelPlacement=false;
      else if(gamepadWorld(padX,padY)){
        padOverlayClick=true;
        int oldX=placeX,oldY=placeY;
        boolean confirming=placement;
        aim(padX,padY,0);
        // With a centered cursor the same Select button can confirm a stationary preview.
        if(!controls.confirmBuild || (confirming && oldX==placeX && oldY==placeY))placeBuilding();
        return true;
      }
    }
    int unit=padOverlay.focusedUnit();
    if(unit<0)return false;
    renderWorld132(world,0,clock);
    padOverlayClick=true;
    padOverlay.clearFocus();
    padClicks143.reset();
    String members=NativeBridge.text(3),id=unit+"\t";
    if(members.startsWith(id)||members.contains("\n"+id))NativeBridge.command(14,unit,0,0,0);
    return true;
  }

  private void finishGamepadBox(long now) {
    if(!gamepadWorld(padX,padY)||placement||DesktopControls.targetingCursor(NativeBridge.value(0,0))){
      padClicks143.reset();
      return;
    }
    padOverlay.selectionBounds(padX,padY,now-padClickAt,zoom,logicalWidth,NativeHud.WORLD_BOTTOM);
    boolean drag=padOverlay.boxReady(zoom);
    int clicks=padClicks143.release(now,padX,padY);
    if(drag){clicks=1;padClicks143.reset();}
    RectF box=padOverlay.box;
    int x=(int)((drag?box.left:padX)/zoom),y=(int)((drag?box.top:padY)/zoom);
    int endX=(int)((drag?box.right:padX)/zoom),endY=(int)((drag?box.bottom:padY)/zoom);
    NativeBridge.command(0,x,y,0,0);
    NativeBridge.command(33,1,1,clicks,0);
    if(drag)NativeBridge.command(0,endX,endY,0,0);
    NativeBridge.command(33,0,1,clicks,0);
    NativeBridge.command(0,(int)(padX/zoom),(int)(padY/zoom),0,0);
  }

  private void gamepadClick(boolean down) {
    if(gamepadOverlayClick(down))return;
    long now=android.os.SystemClock.uptimeMillis();
    if(down){
      syncSelectionOcclusion113(true);
      if(pendingScreen!=null){padClicks143.reset();return;}
      padClickAt=now;padDragPage=page;padDragModal=modal;
      padNativeDrag=gamepadWorld(padX,padY);padTouchDrag=!padNativeDrag;
      if(padNativeDrag){
        boolean selecting=!placement&&!DesktopControls.targetingCursor(NativeBridge.value(0,0));
        int clicks=padClicks143.press(now,padX,padY,selecting);
        if(selecting && gamepad.expandingSelection){
          padOverlay.growing=true;
          padOverlay.selectionBounds(padX,padY,0,zoom,logicalWidth,NativeHud.WORLD_BOTTOM);
          return;
        }
        NativeBridge.command(0,(int)(padX/zoom),(int)(padY/zoom),0,0);
        NativeBridge.command(33,1,1,clicks,0);
      }else {padClicks143.reset();gamepadTouch(MotionEvent.ACTION_DOWN,now);}
    }else{
      if(!padDragPage.equals(page)||!padDragModal.equals(modal)){resetGamepadDrag();return;}
      if(padNativeDrag && padOverlay.growing){
        padOverlay.growing=false;
        finishGamepadBox(now);
      }else if(padNativeDrag) {
        NativeBridge.command(0,(int)(padX/zoom),(int)(padY/zoom),0,0);
        NativeBridge.command(33,0,1,padClicks143.release(now,padX,padY),0);
      }
      else if(padTouchDrag)gamepadTouch(MotionEvent.ACTION_UP,now);
      padNativeDrag=padTouchDrag=false;
    }
  }

  private void gamepadTouch(int action,long now) {
    float scale=physicalScale();
    MotionEvent event=MotionEvent.obtain(padClickAt,now,action,
        padX*scale+(physicalWidth-logicalWidth*scale)/2,
        padY*scale+(physicalHeight-480*scale)/2,0);
    try{touch(event);}finally{event.recycle();}
  }

  private void resetGamepadDrag() {
    padClicks143.reset();
    if(padNativeDrag&&activeGame&&!padOverlay.growing)NativeBridge.command(5,0,0,0,0);
    padOverlay.growing=false;
    padOverlayClick=false;
    if(padTouchDrag)cancelGesture();
    padNativeDrag=padTouchDrag=false;
  }

  private void resetGamepad() {
    eudPadScroll102.reset();
    resetGamepadDrag();padOverlay.reset();gamepadHeld.clear();padPrecision=false;padActive=false;padDevice=-1;
    padPointerX=padPointerY=padCameraX=padCameraY=padHatX=padHatY=0;
    parkWorldPointer137();
  }

  private void advanceGamepad(double milliseconds) {
    if(!padActive||!gamepad.enabled){eudPadScroll102.reset();return;}
    if(padDevice>=0&&InputDevice.getDevice(padDevice)==null){resetGamepad();return;}
    if((padNativeDrag||padTouchDrag)&&(!padDragPage.equals(page)||!padDragModal.equals(modal)))resetGamepadDrag();
    double dt=Math.max(0,Math.min(100,milliseconds))/1000.;
    float oldX=padX,oldY=padY;
    double speed=360*gamepad.pointerSpeed*(padPrecision?.25:1);
    boolean inMatch=gamepadInMatch();
    if(!inMatch){padOverlay.closeWheel();padOverlay.clearFocus();}
    if(padWheelPlacement && (!activeGame||NativeBridge.value(0,0)!=2))padWheelPlacement=false;
    if(padOverlay.wheel&&padOverlay.sameSelection(NativeBridge.value(40,0))){
      eudPadScroll102.reset();
      return;
    }
    if(inMatch&&padOverlay.centered){padX=logicalWidth*.5f;padY=240;}
    else {
      padX=GamepadControls.limit(padX+(float)(padPointerX*speed*dt),logicalWidth);
      padY=GamepadControls.limit(padY+(float)(padPointerY*speed*dt),480);
    }
    if(padX!=oldX||padY!=oldY)padOverlay.clearFocus();
    if(padOverlay.growing)padOverlay.selectionBounds(padX,padY,android.os.SystemClock.uptimeMillis()-padClickAt,zoom,logicalWidth,NativeHud.WORLD_BOTTOM);
    padClicks143.move(padX,padY);
    updateHover(padX,padY,false);
    if(padTouchDrag&&(oldX!=padX||oldY!=padY))gamepadTouch(MotionEvent.ACTION_MOVE,android.os.SystemClock.uptimeMillis());
    if(modal.equals("map-details")&&!padTouchDrag&&pendingScreen==null) {
      float scroll=padCameraY+padHatY+(gamepadHeld.containsKey(KeyEvent.KEYCODE_DPAD_DOWN)?1:0)-(gamepadHeld.containsKey(KeyEvent.KEYCODE_DPAD_UP)?1:0);
      if(scroll!=0)scrollMapDetails((float)(Math.max(-1,Math.min(1,scroll))*220*dt));
    }
    if(activeGame&&page.equals("game")&&modal.isEmpty()&&pendingScreen==null){
      boolean browsing=navigateGamepadSelection();
      float cx=padCameraX+(browsing?0:padDirection(KeyEvent.KEYCODE_DPAD_LEFT,KeyEvent.KEYCODE_DPAD_RIGHT,padHatX));
      float cy=padCameraY+(browsing?0:padDirection(KeyEvent.KEYCODE_DPAD_UP,KeyEvent.KEYCODE_DPAD_DOWN,padHatY));
      if(cx!=0||cy!=0){
        padClicks143.reset();
        if(padWheelPlacement)placement=false;
      }
      if(eudPadScroll102.pan(NativeBridge.value(51,0)!=0,dt*1000,cx,cy,zoom,gamepad.cameraSpeed))
        panCamera(eudPadScroll102.dx,eudPadScroll102.dy);
      else panCamera(Math.max(-1,Math.min(1,cx))*480*gamepad.cameraSpeed*dt/zoom,
          Math.max(-1,Math.min(1,cy))*480*gamepad.cameraSpeed*dt/zoom);
      if(padWheelPlacement&&placement)parkWorldPointer137();
      else if(padNativeDrag||gamepadWorld(padX,padY))NativeBridge.command(0,(int)(padX/zoom),(int)(padY/zoom),0,0);
      else parkWorldPointer137();
    }else eudPadScroll102.reset();
  }

  private void drawGamepadCursor(Canvas canvas) {
    if(!padActive||!gamepad.enabled)return;
    if(gamepadInMatch()){
      padOverlay.drawBox(canvas,zoom);
      padOverlay.drawFocus(canvas,hud);
      if(padOverlay.wheel){
        padOverlay.drawWheel(canvas,hud,padX,padY,logicalWidth,480,padCameraX,padCameraY);
        return;
      }
    }
    drawPointer(canvas,padX,padY,padNativeDrag||gamepadWorld(padX,padY));
  }

  private void drawPointer(Canvas canvas,float x,float y,boolean nativeWorld){
    if(activeGame&&page.equals("game")&&modal.isEmpty()&&nativeWorld){
      try{
        int box=NativeBridge.value(23,0);
        if(box>0&&box<=256){
          if(padCursor==null||padCursor.getWidth()!=box){if(padCursor!=null)padCursor.recycle();padCursor=Bitmap.createBitmap(box,box,Bitmap.Config.ARGB_8888);}
          if(NativeBridge.cursor(padCursor)){canvas.drawBitmap(padCursor,x-box/2f,y-box/2f,NativeArt.PIXELS);return;}
        }
      }catch(Exception ignored){} // Missing cursor artwork must not disable the controller.
    }
    if(!padArrowChecked&&art!=null){
      padArrowChecked=true;
      try{
        byte[] data=art.read("cursor/arrow.grp"),palette=art.read("tileset/badlands.wpe");
        if(data!=null&&data.length>=6&&palette!=null&&palette.length>=1024){
          int count=Math.min(64,NativeArt.u16(data,0)),boxX=NativeArt.u16(data,2),boxY=NativeArt.u16(data,4);
          if(count>0&&data.length>=6+count*8){
            int[] colors=new int[256];for(int i=0;i<256;i++)colors[i]=Color.rgb(palette[i*4]&255,palette[i*4+1]&255,palette[i*4+2]&255);
            padArrows=new Bitmap[count];padArrowX=new int[count];padArrowY=new int[count];
            for(int i=0;i<count;i++){
              padArrows[i]=NativeArt.grp(data,i,colors,false,false);
              padArrowX[i]=(data[6+i*8]&255)-boxX/2;padArrowY[i]=(data[7+i*8]&255)-boxY/2;
            }
          }
        }
      }catch(Exception ignored){}
    }
    if(padArrows!=null&&padArrows.length>0){
      int frame=(int)(clock/100)%padArrows.length;
      if(padArrows[frame]!=null){canvas.drawBitmap(padArrows[frame],x+padArrowX[frame],y+padArrowY[frame],NativeArt.PIXELS);return;}
    }
    // A small high-contrast arrow remains usable with incomplete data imports.
    Path arrow=new Path();arrow.moveTo(x,y);arrow.lineTo(x+1,y+18);arrow.lineTo(x+6,y+13);arrow.lineTo(x+13,y+13);arrow.close();
    Paint pointer=new Paint(Paint.ANTI_ALIAS_FLAG);pointer.setColor(Color.BLACK);pointer.setStyle(Paint.Style.STROKE);pointer.setStrokeWidth(3);canvas.drawPath(arrow,pointer);
    pointer.setStyle(Paint.Style.FILL);pointer.setColor(0xff8fdb55);canvas.drawPath(arrow,pointer);
  }

  @Override
  public boolean onKeyPreIme(int key, android.view.KeyEvent event) {
    // Android can consume Back to dismiss the IME before onKeyDown reaches us.
    // Closing the editor must still enter the render worker's ordered stream.
    if((chatEditing||profileEditing)&&key==KeyEvent.KEYCODE_BACK){
      if(event.getAction()==KeyEvent.ACTION_UP)enqueue(profileEditing?this::cancelProfileDialog:this::closeChat);
      return true;
    }
    return super.onKeyPreIme(key,event);
  }

  @Override
  public boolean onKeyDown(int key, android.view.KeyEvent event) {
    if(profileEditing||chatEditing){
      if(key==KeyEvent.KEYCODE_BACK||key==KeyEvent.KEYCODE_ESCAPE){enqueue(profileEditing?this::cancelProfileDialog:this::closeChat);return true;}
      if(textInput192==null||!textInput192.active())onCreateInputConnection(new android.view.inputmethod.EditorInfo());
      if(textInput192!=null&&textInput192.sendKeyEvent(event))return true;
      return super.onKeyDown(key,event);
    }
    if (key == android.view.KeyEvent.KEYCODE_BACK) {
      back();
      return true;
    }
    if(handleDesktopKey(event))return true;
    return super.onKeyDown(key, event);
  }
}
