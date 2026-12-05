#pragma once

#include "ofMain.h"
#include "ofxGui.h"

#include "presentation/cursorRenderer.h"
#include "presentation/renderer.h"
#include "presentation/depthOfField.h"
#include "presentation/deferredRenderer.h"
#include "presentation/rayTracer.h"
#include "presentation/sdfRenderer.h"
#include "infrastructure/imageExporter.h"
#include "presentation/bezierStrokeTool.h"
#include "presentation/catmullRomTool.h"
#include "presentation/triangulationTool.h"
#include "presentation/transformTool.h"
#include "presentation/ui/palettePreview.h"
#include "presentation/ui/sceneTreePanel.h"
#include "presentation/ui/modelListPanel.h"
#include "domain/histogram.h"
#include "domain/camera/sceneCamera.h"
#include "domain/camera/cameraController.h"
#include "domain/shapes/2d/scenePrimitiveLine.h"
#include "domain/shapes/2d/scenePrimitivePoint.h"
#include "domain/shapes/2d/scenePrimitiveRect.h"
#include "domain/shapes/2d/scenePrimitiveEllipse.h"
#include "vector_shapes/sceneShapeFunkyCircles.h"
#include "vector_shapes/sceneShapeStars.h"
#include "vector_shapes/sceneShapeWave.h"
#include "infrastructure/modelLibrary.h"
#include "domain/shapes/3d/sceneModel3d.h"
#include "domain/shapes/3d/scenePrimitiveCube.h"
#include "domain/shapes/3d/scenePrimitiveSphere.h"
#include "domain/shapes/3d/scenePrimitiveCylinder.h"
#include "domain/shapes/3d/scenePrimitiveCone.h"
#include "domain/shapes/3d/scenePrimitiveBezierSurface.h"
#include "domain/shapes/3d/scenePrimitiveCoonsSurface.h"
#include "domain/shapes/3d/scenePrimitive3d.h"
#include "domain/commands/historyManager.h"
#include "domain/scene/sceneSprite.h"
#include "infrastructure/spriteLibrary.h"
#include "presentation/spriteSheetGenerator.h"
#include "presentation/lightGizmo.h"
#include "domain/lighting/materialLibrary.h"

enum class Primitive3dType {
	Cube,
	Sphere,
	Cylinder,
	Cone,
	BezierSurface,
	CoonsSurface
};

enum class ToolType {
	Select,
	Rect,
	Line,
	Point,
	Ellipse,
	Stars,
	Wave,
	FunkyCircles,
	Bezier,
	CatmullRom,
	Model3d,
	Primitive3d,
	Sprite,
	Triangulation
};

class Application : public ofBaseApp {

public:
	void setup() override;
	void update() override;
	void draw() override;
	void exit() override;

	void keyPressed(ofKeyEventArgs & args) override;
	void keyReleased(ofKeyEventArgs & args) override;
	void mousePressed(int x, int y, int button) override;
	void mouseDragged(int x, int y, int button) override;
	void mouseReleased(int x, int y, int button) override;
	void mouseScrolled(int x, int y, float scrollX, float scrollY) override;
	void windowResized(int w, int h) override;

private:
	Renderer renderer;
	ImageExporter exporter;
	Histogram histogram;
	Scene scene;
	TransformTool transformTool;
	BezierStrokeTool bezierStrokeTool;
	CatmullRomTool catmullRomTool;
	SceneTreePanel sceneTreePanel;
	CursorRenderer cursor;
	ModelLibrary modelLibrary;
	string currentModelId;
	Primitive3dType currentPrimitive3d = Primitive3dType::Cube;
	ModelListPanel modelListPanel;
	SpriteLibrary spriteLibrary;
	SpriteSheetGenerator spriteSheetGenerator;
	size_t currentSpriteIndex = 0;
	HistoryManager history;
	ModelVariant currentVariant;

	ofParameter<int> variantIndex;
	float scrollOffset = 0.0f;
	float maxScroll = 0.0f;
	static constexpr float scrollSpeed = 40.0f;
	static constexpr float scrollbarTrackWidth = 24.0f;
	static constexpr float scrollbarThumbWidth = 10.0f;
	bool isDraggingScrollbar = false;
	float scrollbarDragOffsetY = 0.0f;

	vector<ofColor> palette;
	array<PalettePreview, 4> palettePreviews;
	ofColor lastActiveColor = ofColor();

	ofColor colorRefBackground;
	ofColor colorRefStroke;
	ofColor colorRefFill;
	unordered_map<ofColor *, ofColor> colorRefSelection;
	bool wasMousePressedLastFrame = false;

	ofxPanel gui;
	ofxPanel inspector;
	ofxGuiGroup groupDraw;
	ofxGuiGroup groupCel;
	ofxGuiGroup groupExport;
	ofxGuiGroup groupTransform;

	ofxGuiGroup groupHistory;
	ofxGuiGroup groupVariants;
	ofParameter<bool> variantStretchVertical;
	ofParameter<float> variantVerticalFactor;
	ofParameter<bool> variantStretchHorizontal;
	ofParameter<float> variantHorizontalFactor;
	ofParameter<bool> variantTinted;
	ofParameter<ofColor> variantTintColor;
	ofxColorSlider variantTintSlider;
	ofParameter<bool> variantMetallic;
	ofParameter<float> variantMetalness;

	ofxColorSlider backgroundSlider;
	ofxColorSlider strokeSlider;
	ofxColorSlider fillSlider;
	ofParameter<ofColor> backgroundColor;
	ofParameter<ofColor> strokeColor;
	ofParameter<ofColor> fillColor;
	ofParameter<float> strokeWeight;
	ofParameter<bool> checkerTexture;
	ofParameter<int> textureFilterIndex;
	ofParameter<string> textureFilterLabel;
	TextureFilter textureFilterDefault = TextureFilter::None;
	bool isSyncingTextureFilterGui = false;
	bool checkerDefault = false;
	bool isSyncingCheckerGui = false;

	ofParameter<bool> celShading;
	ofParameter<int> celBands;
	ofParameter<float> celAmbient;
	ofParameter<float> celOutline;
	bool celDefault = false;
	ofParameter<bool> reliefEnabled;
	ofParameter<int> reliefColumns;
	ofParameter<int> reliefRows;
	ofParameter<float> reliefMortar;
	bool reliefDefault = false;
	int reliefColumnsDefault = SceneObject3d::defaultReliefColumns;
	int reliefRowsDefault = SceneObject3d::defaultReliefRows;
	float reliefMortarDefault = SceneObject3d::defaultReliefMortar;
	bool isSyncingReliefGui = false;
	int celBandsDefault = SceneObject3d::defaultCelBands;
	float celAmbientDefault = SceneObject3d::defaultCelAmbient;
	float celOutlineDefault = SceneObject3d::defaultCelOutline;
	bool isSyncingCelGui = false;

	ofParameter<int> exportFps;
	ofParameter<float> exportDuration;

	ofParameter<bool> showGui;
	ofParameter<bool> showSceneTree;

	static constexpr size_t cameraCount = 6;
	array<SceneCamera, cameraCount> cameras { {
		SceneCamera("face", 0.f, 0.f),
		SceneCamera("arriere", 180.f, 0.f),
		SceneCamera("cote gauche", -90.f, 0.f),
		SceneCamera("cote droit", 90.f, 0.f),
		SceneCamera("dessus", 0.f, 89.f),
		SceneCamera("dessous", 0.f, -89.f),
	} };
	size_t activeCameraIndex = 0;
	SceneCamera & activeCamera() { return cameras[activeCameraIndex]; }
	const SceneCamera & activeCamera() const { return cameras[activeCameraIndex]; }

	CameraController cameraController { cameras[0] };
	ofxGuiGroup groupCamera;
	ofParameter<int> cameraSelector;
	ofParameter<string> cameraNameLabel;
	ofxLabel cameraNameLabelGui;
	ofxButton frameCameraButton;
	ofxButton showAllButton;
	ofxButton resetCameraButton;
	ofParameter<float> cameraFov;
	ofParameter<float> cameraNear;
	ofParameter<float> cameraFar;
	ofParameter<bool> cameraOrtho;
	ofParameter<float> transformX;
	ofParameter<float> transformY;
	ofParameter<float> transformRotation;
	ofParameter<float> transformWidth;
	ofParameter<float> transformHeight;

	DepthOfField depthOfField;
	ofxGuiGroup groupDepthOfField;
	ofParameter<bool> depthOfFieldEnabled;

	DeferredRenderer deferredRenderer;
	ofxGuiGroup groupDeferred;
	ofParameter<bool> deferredEnabled;

	RayTracer rayTracer;
	ofxGuiGroup groupRayTracing;
	ofParameter<bool> rayTracingEnabled;
	ofParameter<bool> rayTracingShadows;
	ofParameter<bool> rayTracingFloor;
	ofParameter<bool> rayTracingReflections;
	ofParameter<bool> rayTracingRefractions;
	ofParameter<int> rayTracingBounces;
	ofParameter<float> rayTracingObjectReflectivity;
	ofParameter<float> rayTracingFloorReflectivity;
	
	SdfRenderer sdfRenderer;
	ofxGuiGroup groupSdf;
	ofParameter<bool> sdfEnabled;
	ofParameter<float> sdfSize;
	ofParameter<float> sdfBlend;
	ofParameter<bool> sdfAnimate;

	ofParameter<float> focusDistance;
	ofParameter<float> focusRange;
	ofParameter<float> maxBlur;

	ofxGuiGroup groupSprites;
	ofParameter<string> spriteNameLabel;
	ofxLabel spriteNameLabelGui;
	ofParameter<float> spriteFps;
	ofParameter<bool> spritePlaying;
	ofParameter<int> spriteGenFrames;
	ofParameter<int> spriteGenCellSize;
	ofxButton generateSpriteButton;
	ofParameter<bool> spriteImportDetect;
	ofParameter<int> spriteImportColumns;
	ofParameter<int> spriteImportRows;
	ofParameter<int> spriteImportFrames;
	ofxButton importSpriteFileButton;
	bool isSyncingSpriteGui = false;
	const SceneSprite * spriteGuiSource = nullptr;
  
	ofxGuiGroup groupLights;
	ofParameter<int> lightSelector;
	ofParameter<string> lightNameLabel;
	ofxLabel lightNameLabelGui;
	ofParameter<bool> lightEnabled;
	ofParameter<int> lightType;
	ofParameter<string> lightTypeLabel;
	ofxLabel lightTypeLabelGui;
	ofParameter<ofColor> lightColor;
	ofParameter<glm::vec3> lightPosition;
	ofParameter<glm::vec3> lightTarget;
	ofParameter<float> lightConstant;
	ofParameter<float> lightLinear;
	ofParameter<float> lightQuadratic;
	ofParameter<float> lightSpotAngle;
	ofParameter<float> lightSpotConcentration;
	ofParameter<bool> showLightGizmos;
	int loadedLightIndex = -1;

	ofxGuiGroup groupMaterials;
	ofParameter<int> materialSelector;
	ofParameter<string> materialNameLabel;
	ofxLabel materialNameLabelGui;
	ofParameter<bool> materialsEnabled;
	int materialDefault = materialLibrary::defaultIndex;
	bool isSyncingMaterialGui = false;

	struct SurfaceState {
		float amplitude;
		int resolution;
		bool showControlNet;
	};
	ofxGuiGroup groupSurface;
	ofParameter<float> surfaceAmplitude;
	ofParameter<int> surfaceResolution;
	ofParameter<bool> surfaceShowControlNet;
	SurfaceState surfaceDefault { 0.35f, 12, true };
	unordered_map<SceneParametricSurface *, SurfaceState> surfaceRefSelection;
	bool isSyncingSurfaceGui = false;

	ofxGuiGroup groupSkybox;
	ofParameter<bool> skyboxEnabled;
	ofParameter<int> skyboxIndex;
	ofParameter<string> skyboxFileLabel;
	ofxLabel skyboxFileLabelGui;

	ofxButton importButton;
	ofxButton recordButton;
	ofxButton resetButton;
	ofxButton histogramButton;
	ofxButton importModelButton;
	ofxButton undoButton;
	ofxButton redoButton;

	ToolType toolType = ToolType::Select;
	TriangulationTool triangulationTool;
	glm::vec2 mousePressPos;
	glm::vec2 mouseCurrentPos;
	bool isMouseButtonPressed = false;
	bool histogramRequested = false;
	bool isSyncingTransformGui = false;
	SceneObject * transformEditTarget = nullptr;
	TransformState transformEditStart;

	void setupTheme();
	void setupImportGui();
	void setupDrawGui();
	void setupExportGui();
	void setupMiscGui();
	void setupTransformGui();
	void placeInspector();

	void syncTransformGui();
	void syncCheckerGui();
	void syncTextureFilterGui();
	void syncCelGui();
	void syncReliefGui();
	void setupCelGui();
	void addColorPicker(ofxColorSlider & slider, ofParameter<ofColor> & color, PalettePreview & preview,
		const string & name, const ofColor & initialColor);
	glm::vec2 modelListOrigin() const;
	float sidebarContentHeight() const;

	void onColorChanged(ofColor & color);
	void onStrokeColorChanged(ofColor & color);
	void onFillColorChanged(ofColor & color);
	void onCheckerTextureChanged(bool & enabled);
	void onTextureFilterChanged(int & selectedIndex);
	void onCelShadingChanged(bool & enabled);
	void onCelBandsChanged(int & bands);
	void onCelAmbientChanged(float & ambient);
	void onCelOutlineChanged(float & outline);
	void onReliefChanged(bool & enabled);
	void onReliefColumnsChanged(int & columns);
	void onReliefRowsChanged(int & rows);
	void onReliefMortarChanged(float & mortar);
	void onImportPressed();
	void onRecordPressed();
	void onResetPressed();
	void onHistogramPressed();
	void onFocusPressed();
	void onImportModelPressed();
	void onTransformChanged(float & value);

	void setupHistoryGui();
	void onUndoPressed();
	void onRedoPressed();
	void commitColorChanges();
	void commitTransformChanges();
	void syncColorReferences();
	void setupSurfaceGui();
	void syncSurfaceGui();
	void applySurfaceGui();
	void onSurfaceAmplitudeChanged(float & value);
	void onSurfaceResolutionChanged(int & value);
	void onSurfaceShowControlNetChanged(bool & value);
	vector<SceneParametricSurface *> selectedSurfaces() const;
	void syncSurfaceReferences();
	void commitSurfaceChanges();

	void setupVariantGui();
	void resetVariantGui();
	ModelVariant variantFromGui() const;

	void updateSidebarScroll();
	void drawSidebarScrollbar() const;
	bool isOverScrollbarThumb(int x, int y) const;
	void setScrollFromThumbY(float thumbScreenY);

	void setToolType(ToolType mode);
	void deleteSelectedObject();
	void removeSelectedPaletteColor();
	void clearPaletteSelection();

	float canvasLeft() const;
	float canvasRight() const;
	void computeHistogram(const ofRectangle & canvas);
	void drawSidebarBackground() const;
	void drawCollapsedGuiButton() const;
	void drawRecordingIndicator() const;
	CursorState currentCursorState(const glm::vec2 & mouse) const;

	unique_ptr<ScenePrimitive> makeShape(ToolType type, const glm::vec2 & start, const glm::vec2 & end) const;
	void addVectorShape();
	void commitTriangulation();
	void applyDrawStyle(ScenePrimitive & primitive) const;

	unique_ptr<SceneModel3d> makeModel(const glm::vec2 & start, const glm::vec2 & end) const;
	void addModel();
	void selectNextModel();
	void rotateSelectedModels(float degrees);
	void toggleBoundingBoxes();
	bool moveSelectedModelsDepth(float delta);

	void setupSpriteGui();
	void selectSpriteAnimation(size_t index);
	unique_ptr<SceneSprite> makeSprite(const glm::vec2 & start, const glm::vec2 & end) const;
	void addSprite();
	void updateSprites(float deltaSeconds);
	void syncSpriteGui();
	vector<SceneSprite *> selectedSprites() const;
	void onSpriteFpsChanged(float & value);
	void onSpritePlayingChanged(bool & value);
	void onGenerateSpritePressed();
	void onImportSpriteFilePressed();

	void setupCameraGui();
	void setupSkyboxGui();
	void setupMaterialGui();
	void syncMaterialGui();
	void onMaterialChanged(int & index);
	void onMaterialsEnabledChanged(bool & enabled);
	void setupLightGui();
	void resetLights();
	int selectedLightIndex() const;
	void loadLightToGui(int index);
	void syncLightGui();
	void syncSkyboxSliderBounds();
	void syncSkyboxFileLabel();
	void onSkyboxIndexChanged(int & value);
	void setupDepthOfFieldGui();
	void setupDeferredGui();
	void setupRayTracingGui();
	void setupSdfGui();
	void resetCamera();
	void selectCamera(size_t index);
	void onCameraSelectorChanged(int & value);
	void loadCameraAttributesToGui();
	void frameCameraOnObject();
	bool isolateSelection();
	void showWholeScene();
	void syncModelCameras();
	void drawCameraLabel() const;
	bool isOverUi(int x, int y) const;

	unique_ptr<ScenePrimitive3d> makePrimitive3d(const glm::vec2 & start, const glm::vec2 & end) const;
	void addPrimitive3d();
	void selectPrimitive3d(Primitive3dType type);

	array<ofParameter<float> *, 5> transformParameters();

	template <typename Method>
	void listenToButton(ofxButton & button, Method method) {
		guiListeners.push(button.getParameter().cast<void>().newListener(this, method));
	}

	// Must stay declared last: members are destroyed in reverse order, so these listeners
	// disconnect before the parameters and buttons they watch.
	ofEventListeners guiListeners;
};
