#include "application.h"
#include "domain/scene/sceneImage.h"
#include "domain/shapes/2d/scenePrimitiveEllipse.h"
#include "domain/shapes/2d/scenePrimitiveLine.h"
#include "domain/shapes/2d/scenePrimitivePoint.h"
#include "domain/shapes/2d/scenePrimitiveRect.h"
#include "vector_shapes/sceneShapeFunkyCircles.h"
#include "vector_shapes/sceneShapeStars.h"
#include "vector_shapes/sceneShapeWave.h"
#include "domain/commands/addObjectCommand.h"
#include "domain/commands/removeObjectCommand.h"
#include "domain/commands/parameterCommand.h"
#include "domain/commands/compositeCommand.h"
#include "domain/commands/depthCommand.h"
#include "domain/commands/rotateYCommand.h"
#include "presentation/ui/theme.h"
#include "presentation/ui/defaults.h"
#include "domain/commands/colorCommand.h"
#include "domain/commands/valueCommand.h"

using namespace std;

namespace {
	const ofRectangle collapsedGuiButton(10, 10, 30, 30);
	const glm::vec2 collapsedGuiIconOffset(10, 18);

	constexpr float importMarginLeft = 50.0f;
	constexpr float importTop = 100.0f;
	constexpr float importCascadeOffset = 30.0f;
	constexpr size_t importCascadeSteps = 10;

	constexpr float histogramMargin = 20.0f;
	constexpr float histogramWidth = 300.0f;
	constexpr float histogramHeight = 120.0f;
	constexpr float histogramMarginBottom = 30.0f;

	constexpr float recordingIndicatorRight = 120.0f;
	constexpr float recordingIndicatorTop = 30.0f;
	constexpr float recordingIndicatorRadius = 8.0f;
	const glm::vec2 recordingLabelOffset(15, 5);

	constexpr float minShapeSize = 3.0f;

	constexpr float modelListGap = 10.0f;

	constexpr float rotationStep = 15.0f;
	constexpr float depthStep = 10.0f;
	constexpr float depthLimit = 5000.0f;

	bool isLargeEnough(ToolType type, const glm::vec2 & start, const glm::vec2 & end) {
		glm::vec2 extent = glm::abs(end - start);
		switch (type) {
		case ToolType::Rect:
		case ToolType::Ellipse:
		case ToolType::Stars:
		case ToolType::Wave:
		case ToolType::FunkyCircles:
			return extent.x >= minShapeSize && extent.y >= minShapeSize;
		case ToolType::Line:
			return glm::length(extent) >= minShapeSize;
		case ToolType::Point:
		case ToolType::Bezier:
		case ToolType::CatmullRom:
		case ToolType::Model3d:
		case ToolType::Select:
		case ToolType::Primitive3d:
		case ToolType::Sprite:
		case ToolType::Triangulation:
			return true;
		}
		return true;
	}

	string shapeLabel(ToolType type) {
		switch (type) {
		case ToolType::Rect:
			return "rectangle";
		case ToolType::Line:
			return "ligne";
		case ToolType::Point:
			return "point";
		case ToolType::Ellipse:
			return "ellipse";
		case ToolType::Stars:
			return "etoile";
		case ToolType::Wave:
			return "vague";
		case ToolType::FunkyCircles:
			return "cercles funky";
		case ToolType::Bezier:
			return "bezier";
		case ToolType::CatmullRom:
			return "catmull-rom";
		case ToolType::Triangulation:
			return "triangulation";
		case ToolType::Select:
		case ToolType::Model3d:
		case ToolType::Primitive3d:
		case ToolType::Sprite:
			break;
		}
		return "objet";
	}

	string primitive3dLabel(Primitive3dType type) {
		switch (type) {
		case Primitive3dType::Cube:
			return "cube";
		case Primitive3dType::Sphere:
			return "sphere";
		case Primitive3dType::Cylinder:
			return "cylindre";
		case Primitive3dType::Cone:
			return "cone";
		case Primitive3dType::BezierSurface:
			return "surface de bezier";
		case Primitive3dType::CoonsSurface:
			return "surface de coons";
		}
		return "primitive 3d";
	}

}

void Application::setup() {

#ifdef _WIN32
	FILE * console;
	freopen_s(&console, "CONOUT$", "w", stdout);
	freopen_s(&console, "CONOUT$", "w", stderr);
#endif

	ofSetWindowTitle("interface (u) graphe (i) ");
	ofLog() << "<app::setup>";

	setupTheme();
	ofDisableArbTex();
	depthOfField.setup();
	deferredRenderer.setup();
	rayTracer.setup();
	sdfRenderer.setup();
	renderer.setup();
	cursor.setup();

	gui.setup("interface", "setting.json", 0, 0);
	palette = defaults::defaultPalette();

	transformTool.setHistory(&history);

	setupImportGui();
	setupDrawGui();
	setupTransformGui();
	setupExportGui();
	setupHistoryGui();
	setupCameraGui();
	setupLightGui();
	setupMaterialGui();
	setupSurfaceGui();
	setupSkyboxGui();
	setupDepthOfFieldGui();
	setupDeferredGui();
	setupRayTracingGui();
	setupSdfGui();

	spriteLibrary.setup();
	setupSpriteGui();

	setupMiscGui();
	syncColorReferences();

	for (auto & camera : cameras) camera.reset();
	selectCamera(0);
	placeInspector();
	
}

void Application::setupTheme() {
	ofxGuiSetDefaultWidth(theme::guiWidth);
	ofxGuiSetDefaultHeight(theme::guiRowHeight);
	ofxGuiSetFillColor(theme::accentColor);
	ofxGuiSetBackgroundColor(theme::panelColor);
	ofxGuiSetBorderColor(theme::panelBorderColor);
	ofxGuiSetHeaderColor(theme::sidebarColor);
	ofxGuiSetTextColor(theme::textColor);
	ofxGuiSetFont(theme::guiFontPath, theme::guiFontSize);
}

void Application::setupImportGui() {
	importButton.setup("Importer une image");
	listenToButton(importButton, &Application::onImportPressed);
	gui.add(&importButton);

	importModelButton.setup("Importer un modele 3D");
	listenToButton(importModelButton, &Application::onImportModelPressed);
	gui.add(&importModelButton);
}

void Application::setupDrawGui() {
	groupDraw.setup("outils de dessin");

	addColorPicker(backgroundSlider, backgroundColor, palettePreviews[0], "couleur du canevas", defaults::defaultBackgroundColor);
	addColorPicker(strokeSlider, strokeColor, palettePreviews[1], "couleur du trait", defaults::defaultStrokeColor);
	addColorPicker(fillSlider, fillColor, palettePreviews[2], "couleur de remplissage", defaults::defaultFillColor);
	groupDraw.add(strokeWeight.set("largeur de la ligne", defaults::defaultStrokeWeight, 0.0f, 10.0f));
	groupDraw.add(checkerTexture.set("texture damier", true));
	guiListeners.push(checkerTexture.newListener(this, &Application::onCheckerTextureChanged));

	const int lastFilterIndex = static_cast<int>(TextureFilter::Count) -1;
	groupDraw.add(textureFilterIndex.set("filtre de texture", 0, 0, lastFilterIndex));
	groupDraw.add(textureFilterLabel.set("filtre actif", proceduralTexture::filterName(TextureFilter::None)));
	guiListeners.push(textureFilterIndex.newListener(this, &Application::onTextureFilterChanged));
	groupDraw.add(reliefEnabled.set("effet de relief", false));
	groupDraw.add(reliefColumns.set("briques en largeur", SceneObject3d::defaultReliefColumns, 1, 16));
	groupDraw.add(reliefRows.set("briques en hauteur", SceneObject3d::defaultReliefRows, 1, 24));
	groupDraw.add(reliefMortar.set("largeur du joint", SceneObject3d::defaultReliefMortar, 0.02f, 0.45f));
	guiListeners.push(reliefEnabled.newListener(this, &Application::onReliefChanged));
	guiListeners.push(reliefColumns.newListener(this, &Application::onReliefColumnsChanged));
	guiListeners.push(reliefRows.newListener(this, &Application::onReliefRowsChanged));
	guiListeners.push(reliefMortar.newListener(this, &Application::onReliefMortarChanged));

	setupCelGui();

	guiListeners.push(strokeColor.newListener(this, &Application::onStrokeColorChanged));
	guiListeners.push(fillColor.newListener(this, &Application::onFillColorChanged));
	setupVariantGui();
	groupDraw.add(&groupVariants);

	gui.add(&groupDraw);
}

void Application::setupCelGui() {
	groupCel.setup("cel shading");
	groupCel.add(celShading.set("activer", false));
	groupCel.add(celBands.set("bandes", SceneObject3d::defaultCelBands, 2, 6));
	groupCel.add(celAmbient.set("ambiance", SceneObject3d::defaultCelAmbient, 0.0f, 1.0f));
	groupCel.add(celOutline.set("contour", SceneObject3d::defaultCelOutline, 0.0f, 0.5f));
	guiListeners.push(celShading.newListener(this, &Application::onCelShadingChanged));
	guiListeners.push(celBands.newListener(this, &Application::onCelBandsChanged));
	guiListeners.push(celAmbient.newListener(this, &Application::onCelAmbientChanged));
	guiListeners.push(celOutline.newListener(this, &Application::onCelOutlineChanged));
	groupDraw.add(&groupCel);
}

void Application::setupVariantGui() {
	groupVariants.setup("variantes 3D");

	groupVariants.add(variantStretchVertical.set("etirement vertical", false));
	groupVariants.add(variantVerticalFactor.set("degre vertical", defaults::defaultStretchFactor, defaults::minStretchFactor, defaults::maxStretchFactor));

	groupVariants.add(variantStretchHorizontal.set("etirement horizontal", false));
	groupVariants.add(variantHorizontalFactor.set("degre horizontal", defaults::defaultStretchFactor, defaults::minStretchFactor, defaults::maxStretchFactor));

	groupVariants.add(variantTinted.set("teinte", false));
	variantTintColor.set("couleur de teinte", defaults::defaultTintColor, ofColor(0, 0), ofColor(255, 255));
	variantTintSlider.setup(variantTintColor);
	palettePreviews[3].setup(palette, variantTintColor, groupVariants.getWidth());
	variantTintSlider.add(&palettePreviews[3]);
	groupVariants.add(&variantTintSlider);
	guiListeners.push(variantTintColor.newListener(this, &Application::onColorChanged));

	groupVariants.add(variantMetallic.set("metallique", false));
	groupVariants.add(variantMetalness.set("degre metallique", defaults::defaultMetalness, 0.0f, 1.0f));
}

void Application::resetVariantGui() {
	variantStretchVertical = false;
	variantVerticalFactor = defaults::defaultStretchFactor;
	variantStretchHorizontal = false;
	variantHorizontalFactor = defaults::defaultStretchFactor;
	variantTinted = false;
	variantTintColor = defaults::defaultTintColor;
	variantMetallic = false;
	variantMetalness = defaults::defaultMetalness;
}

ModelVariant Application::variantFromGui() const {
	ModelVariant v;
	v.stretchVertical = variantStretchVertical;
	v.verticalFactor = variantVerticalFactor;
	v.stretchHorizontal = variantStretchHorizontal;
	v.horizontalFactor = variantHorizontalFactor;
	v.tinted = variantTinted;
	v.tint = variantTintColor;
	v.metallic = variantMetallic;
	v.metalness = variantMetalness;
	return v;
}

void Application::setupTransformGui() {
	inspector.setup("inspecteur", "inspector.json", 0, 0);
	groupTransform.setup("transformation");
	groupTransform.add(transformX.set("x", 0.0f, 0.0f, 2000.0f));
	groupTransform.add(transformY.set("y", 0.0f, 0.0f, 2000.0f));
	groupTransform.add(transformRotation.set("rotation", 0.0f, -180.0f, 180.0f));
	groupTransform.add(transformWidth.set("largeur", 100.0f, SceneObject::minSize, 2000.0f));
	groupTransform.add(transformHeight.set("hauteur", 100.0f, SceneObject::minSize, 2000.0f));

	for (auto * parameter : transformParameters()) {
		guiListeners.push(parameter->newListener(this, &Application::onTransformChanged));
	}
	inspector.add(&groupTransform);
}

void Application::placeInspector() {
	inspector.setPosition(ofGetWidth() - inspector.getWidth(), 0);
}

void Application::addColorPicker(ofxColorSlider & slider, ofParameter<ofColor> & color, PalettePreview & preview,
	const string & name, const ofColor & initialColor) {
	color.set(name, initialColor, ofColor(0, 0), ofColor(255, 255));
	slider.setup(color);
	preview.setup(palette, color, groupDraw.getWidth());
	slider.add(&preview);
	groupDraw.add(&slider);
	guiListeners.push(color.newListener(this, &Application::onColorChanged));
}

glm::vec2 Application::modelListOrigin() const {
	return glm::vec2(0.0f, gui.getShape().getBottom() + modelListGap);
}

float Application::sidebarContentHeight() const {
	return gui.getHeight() + modelListGap + modelListPanel.getHeight(modelLibrary.ids().size());
}

void Application::setupExportGui() {
	groupExport.setup("exportation d'images");
	groupExport.add(exportFps.set("images/sec", 24, 1, 60));
	groupExport.add(exportDuration.set("duree (s, 0=illimite)", 5.0f, 0.0f, 60.0f));

	recordButton.setup("enregistrer / arreter (r)");
	listenToButton(recordButton, &Application::onRecordPressed);
	groupExport.add(&recordButton);

	gui.add(&groupExport);
}

void Application::setupSurfaceGui() {
	groupSurface.setup("surface parametrique");
	groupSurface.add(surfaceAmplitude.set("amplitude", surfaceDefault.amplitude, 0.0f, 1.0f));
	groupSurface.add(surfaceResolution.set("resolution", surfaceDefault.resolution, SceneParametricSurface::minResolution, SceneParametricSurface::maxResolution));
	groupSurface.add(surfaceShowControlNet.set("afficher le controle", surfaceDefault.showControlNet));
	guiListeners.push(surfaceAmplitude.newListener(this, &Application::onSurfaceAmplitudeChanged));
	guiListeners.push(surfaceResolution.newListener(this, &Application::onSurfaceResolutionChanged));
	guiListeners.push(surfaceShowControlNet.newListener(this, &Application::onSurfaceShowControlNetChanged));
	gui.add(&groupSurface);
}

vector<SceneParametricSurface *> Application::selectedSurfaces() const {
	vector<SceneParametricSurface *> surfaces;
	for (SceneObject * object : transformTool.getSelection()) {
		if (auto * surface = dynamic_cast<SceneParametricSurface *>(object)) surfaces.push_back(surface);
	}
	return surfaces;
}

void Application::syncSurfaceGui() {
	const auto surfaces = selectedSurfaces();
	const SurfaceState displayed = surfaces.empty()
		? surfaceDefault
		: SurfaceState { surfaces.front()->amplitude, surfaces.front()->resolution, surfaces.front()->showControlNet };

	isSyncingSurfaceGui = true;
	if (surfaceAmplitude.get() != displayed.amplitude) surfaceAmplitude = displayed.amplitude;
	if (surfaceResolution.get() != displayed.resolution) surfaceResolution = displayed.resolution;
	if (surfaceShowControlNet.get() != displayed.showControlNet) surfaceShowControlNet = displayed.showControlNet;
	isSyncingSurfaceGui = false;
}

void Application::applySurfaceGui() {
	if (isSyncingSurfaceGui) return;

	const SurfaceState state { surfaceAmplitude.get(), surfaceResolution.get(), surfaceShowControlNet.get() };
	const auto surfaces = selectedSurfaces();
	if (surfaces.empty()) {
		surfaceDefault = state;
		return;
	}
	for (SceneParametricSurface * surface : surfaces) {
		surface->amplitude = state.amplitude;
		surface->resolution = state.resolution;
		surface->showControlNet = state.showControlNet;
	}
}

void Application::onSurfaceAmplitudeChanged(float &) { applySurfaceGui(); }
void Application::onSurfaceResolutionChanged(int &) { applySurfaceGui(); }
void Application::onSurfaceShowControlNetChanged(bool &) { applySurfaceGui(); }

void Application::syncSurfaceReferences() {
	surfaceRefSelection.clear();
	for (SceneParametricSurface * surface : selectedSurfaces()) {
		surfaceRefSelection[surface] = { surface->amplitude, surface->resolution, surface->showControlNet };
	}
}

void Application::commitSurfaceChanges() {
	vector<unique_ptr<Command>> changes;
	for (auto & [surface, before] : surfaceRefSelection) {
		if (before.amplitude != surface->amplitude) {
			changes.push_back(make_unique<ValueCommand<float>>(surface->amplitude, before.amplitude, surface->amplitude));
		}
		if (before.resolution != surface->resolution) {
			changes.push_back(make_unique<ValueCommand<int>>(surface->resolution, before.resolution, surface->resolution));
		}
		if (before.showControlNet != surface->showControlNet) {
			changes.push_back(make_unique<ValueCommand<bool>>(surface->showControlNet, before.showControlNet, surface->showControlNet));
		}
	}

	if (changes.empty()) return;

	if (changes.size() == 1) {
		history.push(move(changes.front()));
	} else {
		history.push(make_unique<CompositeCommand>(move(changes)));
	}
}

void Application::setupMiscGui() {
	resetButton.setup("Reinitialiser");
	listenToButton(resetButton, &Application::onResetPressed);
	gui.add(&resetButton);

	gui.add(showGui.set("visible", true));
	gui.add(showSceneTree.set("graphe de scene (i)", false));

	histogramButton.setup("Calculer l'histogramme");
	listenToButton(histogramButton, &Application::onHistogramPressed);
	gui.add(&histogramButton);
}

void Application::update() {
	renderer.backgroundColor = backgroundColor;
	syncSkyboxSliderBounds();
	syncTransformGui();
	syncCheckerGui();
	syncLightGui();
	syncTextureFilterGui();
	syncCelGui();
	syncReliefGui();
	syncMaterialGui();
	syncSurfaceGui();
	sceneTreePanel.rightOffset = ofGetWidth() - canvasRight();
	transformTool.setCanvas(ofRectangle(canvasLeft(), 0, canvasRight() - canvasLeft(), ofGetHeight()));

	cameraController.update(ofGetLastFrameTime());
	activeCamera().setFov(cameraFov);
	activeCamera().setClip(cameraNear, cameraFar);
	activeCamera().setOrtho(cameraOrtho);
	syncModelCameras();

	currentVariant = variantFromGui();

	updateSprites(static_cast<float>(ofGetLastFrameTime()));
	syncSpriteGui();

	bool mouseDown = ofGetMousePressed();

	if (!mouseDown && wasMousePressedLastFrame) {
		commitColorChanges();
		commitSurfaceChanges();
	}

	if (!mouseDown) {
		syncColorReferences();
		syncSurfaceReferences();
		commitTransformChanges();
	}

	wasMousePressedLastFrame = mouseDown;
}

void Application::updateSidebarScroll() {
	float contentHeight = sidebarContentHeight();
	float visibleHeight = static_cast<float>(ofGetHeight());

	maxScroll = max(0.0f, contentHeight - visibleHeight);
	scrollOffset = ofClamp(scrollOffset, 0.0f, maxScroll);

	gui.setPosition(0, -scrollOffset);
}

void Application::drawSidebarScrollbar() const {
	float trackHeight = static_cast<float>(ofGetHeight());
	float contentHeight = max(sidebarContentHeight(), trackHeight);
	float trackX = gui.getWidth() + (scrollbarTrackWidth - scrollbarThumbWidth) * 0.5f;

	float thumbHeight = ofClamp(trackHeight * (trackHeight / contentHeight), 20.0f, trackHeight);
	float thumbY = maxScroll > 0.0f ? (scrollOffset / maxScroll) * (trackHeight - thumbHeight) : 0.0f;

	ofPushStyle();
	ofFill();
	ofSetColor(theme::panelColor);
	ofDrawRectangle(trackX, 0, scrollbarThumbWidth, trackHeight);

	ofSetColor(maxScroll > 0.0f ? theme::accentColor : theme::panelBorderColor);
	ofDrawRectangle(trackX, thumbY, scrollbarThumbWidth, thumbHeight);
	ofPopStyle();
}

bool Application::isOverScrollbarThumb(int x, int y) const {
	if (maxScroll <= 0.0f) return false;

	float trackHeight = static_cast<float>(ofGetHeight());
	float contentHeight = max(sidebarContentHeight(), trackHeight);
	float trackX = gui.getWidth() + (scrollbarTrackWidth - scrollbarThumbWidth) * 0.5f;

	float thumbHeight = ofClamp(trackHeight * (trackHeight / contentHeight), 20.0f, trackHeight);
	float thumbY = (scrollOffset / maxScroll) * (trackHeight - thumbHeight);

	return x >= trackX && x <= trackX + scrollbarThumbWidth
		&& y >= thumbY && y <= thumbY + thumbHeight;
}

void Application::setScrollFromThumbY(float thumbScreenY) {
	float trackHeight = static_cast<float>(ofGetHeight());
	float contentHeight = max(sidebarContentHeight(), trackHeight);
	float thumbHeight = ofClamp(trackHeight * (trackHeight / contentHeight), 20.0f, trackHeight);

	float usableTrack = trackHeight - thumbHeight;
	if (usableTrack <= 0.0f) return;

	float ratio = ofClamp((thumbScreenY - scrollbarDragOffsetY) / usableTrack, 0.0f, 1.0f);
	scrollOffset = ratio * maxScroll;
}

void Application::setupHistoryGui() {
	groupHistory.setup("historique");

	undoButton.setup("annuler (ctrl+z)");
	listenToButton(undoButton, &Application::onUndoPressed);
	groupHistory.add(&undoButton);

	redoButton.setup("refaire (ctrl+y)");
	listenToButton(redoButton, &Application::onRedoPressed);
	groupHistory.add(&redoButton);

	gui.add(&groupHistory);
}

void Application::onUndoPressed() {
	if (history.canUndo()) {
		transformTool.clearSelection();
		history.undo();
		syncColorReferences();
		syncSurfaceReferences();
	}
}

void Application::onRedoPressed() {
	if (history.canRedo()) {
		transformTool.clearSelection();
		history.redo();
		syncColorReferences();
		syncSurfaceReferences();
	}
}

void Application::syncColorReferences() {
	colorRefBackground = backgroundColor;
	colorRefStroke = strokeColor;
	colorRefFill = fillColor;

	colorRefSelection.clear();
	for (SceneObject * object : transformTool.getSelection()) {
		if (auto * primitive = dynamic_cast<ScenePrimitive *>(object)) {
			colorRefSelection[&primitive->fillColor] = primitive->fillColor;
			colorRefSelection[&primitive->lineColor] = primitive->lineColor;
		} else if (auto * primitive3d = dynamic_cast<ScenePrimitive3d *>(object)) {
			colorRefSelection[&primitive3d->color] = primitive3d->color;
		}
	}
}

void Application::commitColorChanges() {
	vector<unique_ptr<Command>> changes;

	if (backgroundColor.get() != colorRefBackground) {
		changes.push_back(make_unique<ParameterCommand<ofColor>>(backgroundColor, colorRefBackground, backgroundColor.get()));
	}
	if (strokeColor.get() != colorRefStroke) {
		changes.push_back(make_unique<ParameterCommand<ofColor>>(strokeColor, colorRefStroke, strokeColor.get()));
	}
	if (fillColor.get() != colorRefFill) {
		changes.push_back(make_unique<ParameterCommand<ofColor>>(fillColor, colorRefFill, fillColor.get()));
	}
	for (auto & [target, before] : colorRefSelection) {
		if (*target != before) {
			changes.push_back(make_unique<ColorCommand>(*target, before, *target));
		}
	}

	if (changes.empty()) return;

	if (changes.size() == 1) {
		history.push(move(changes.front()));
	} else {
		history.push(make_unique<CompositeCommand>(move(changes)));
	}
}

void Application::draw() {
	float left = canvasLeft();
	float right = canvasRight();
	ofRectangle canvas(left, 0, right - left, ofGetHeight());

	SkyboxViewOptions skyboxView;
	skyboxView.enabled = skyboxEnabled;
	skyboxView.activeIndex = static_cast<int>(skyboxIndex);

	if (deferredEnabled) {
		deferredRenderer.draw(scene, activeCamera(), skyboxView, renderer.getSkyboxCatalog());
	} else if (depthOfFieldEnabled) {
		depthOfField.begin();
		renderer.draw(scene, activeCamera(), skyboxView);
		depthOfField.end();
		depthOfField.draw(activeCamera(), focusDistance, focusRange, maxBlur);
	} else {
		renderer.draw(scene, activeCamera(), skyboxView);
	}

	if (rayTracingEnabled) {
		RayTracingOptions options;
		options.shadows = rayTracingShadows;
		options.floor = rayTracingFloor;
		options.reflections = rayTracingReflections;
		options.refractions = rayTracingRefractions;
		options.maxBounces = rayTracingBounces;
		options.objectReflectivity = rayTracingObjectReflectivity;
		options.floorReflectivity = rayTracingFloorReflectivity;
		rayTracer.draw(scene, activeCamera(), canvas, options);
	}

	if (sdfEnabled) {
		SdfOptions options;
		options.size = sdfSize;
		options.blend = sdfBlend;
		options.animate = sdfAnimate;
		sdfRenderer.draw(activeCamera(), canvas, options);
	}

	if (histogramRequested) {
		computeHistogram(canvas);
	}

	exporter.captureX = static_cast<int>(canvas.x);
	exporter.captureY = static_cast<int>(canvas.y);
	exporter.captureWidth = static_cast<int>(canvas.width);
	exporter.captureHeight = static_cast<int>(canvas.height);
	exporter.capture();

	if (showLightGizmos) {
		activeCamera().begin();
		lightGizmo::draw(scene.lighting, selectedLightIndex());
		activeCamera().end();
	}

	if (showGui) {
		drawSidebarBackground();
	}

	transformTool.drawOverlay();
	drawCameraLabel();

	if (toolType == ToolType::CatmullRom && catmullRomTool.isActive()) {
		catmullRomTool.draw(glm::vec2(ofGetMouseX(), ofGetMouseY()), strokeColor.get(), strokeWeight);
	}

	if (isMouseButtonPressed) {
		if (toolType == ToolType::Bezier && bezierStrokeTool.isActive()) {
			bezierStrokeTool.draw();
		} else if (toolType == ToolType::Model3d) {
			if (auto preview = makeModel(mousePressPos, mouseCurrentPos)) {
				activeCamera().begin();
				scene.lighting.enableAll();
				preview->render();
				scene.lighting.disableAll();
				activeCamera().end();
			}
		} else if (toolType == ToolType::Primitive3d) {
			auto preview = makePrimitive3d(mousePressPos, mouseCurrentPos);
			activeCamera().begin();
			scene.lighting.enableAll();
			preview->render();
			scene.lighting.disableAll();
			activeCamera().end();
		} else if (toolType == ToolType::Sprite) {
			if (auto preview = makeSprite(mousePressPos, mouseCurrentPos)) preview->render();
		} else if (auto preview = makeShape(toolType, mousePressPos, mouseCurrentPos)) {
			preview->draw();
		}
	}

	if (toolType == ToolType::Triangulation) {
		triangulationTool.draw(strokeColor);
		ofDrawBitmapString("triangulation : " + ofToString(triangulationTool.pointCount())
			+ " sommets  [clic] ajouter  [entree] trianguler  [retour arriere] retirer",
			canvasLeft() + 10, ofGetHeight() - 10);
	}

	if (exporter.isRecording) {
		drawRecordingIndicator();
	}

	if (toolType == ToolType::Model3d) {
		ofDrawBitmapString("variante: " + currentVariant.label(),
			canvasLeft() + 10, ofGetHeight() - 10);
	}

	if (histogram.is_computed()) {
		histogram.draw(ofRectangle(left + histogramMargin, ofGetHeight() - histogramMarginBottom - histogramHeight,
			histogramWidth, histogramHeight));
	}

	if (showSceneTree) {
		sceneTreePanel.draw(scene, transformTool.getSelection(), glm::vec2(ofGetMouseX(), ofGetMouseY()));
	}

	undoButton.setBackgroundColor(history.canUndo() ? ofColor(90, 140, 240) : ofColor(50, 50, 55));
	redoButton.setBackgroundColor(history.canRedo() ? ofColor(90, 140, 240) : ofColor(50, 50, 55));

	if (showGui) {
		updateSidebarScroll();

		glEnable(GL_SCISSOR_TEST);
		glScissor(0, 0, static_cast<int>(gui.getWidth()), ofGetHeight());

		gui.draw();

		glDisable(GL_SCISSOR_TEST);

		drawSidebarScrollbar();

		inspector.draw();
		modelListPanel.draw(modelLibrary.ids(),
			toolType == ToolType::Model3d ? currentModelId : "",
			modelListOrigin(), gui.getWidth(), glm::vec2(ofGetMouseX(), ofGetMouseY()));
	} else {
		drawCollapsedGuiButton();
	}

	glm::vec2 mouse(ofGetMouseX(), ofGetMouseY());
	cursor.draw(currentCursorState(mouse), mouse);
}

void Application::computeHistogram(const ofRectangle & canvas) {
	histogramRequested = false;

	ofImage capture;
	capture.grabScreen(static_cast<int>(canvas.x), static_cast<int>(canvas.y),
		static_cast<int>(canvas.width), static_cast<int>(canvas.height));

	if (!capture.isAllocated()) {
		ofLogWarning() << "histogramme: capture échouée";
		return;
	}
	histogram.compute(capture);
	ofLog() << "histogramme calculé";
}

void Application::syncTransformGui() {
	const auto & selected = transformTool.getSelection();
	string title = selected.size() == 1 ? "inspecteur : " + (*selected.begin())->name : "inspecteur";
	if (inspector.getName() != title) inspector.setName(title);

	if (selected.size() != 1) return;
	SceneObject * selection = *selected.begin();

	ofRectangle bounds = selection->getBounds();
	glm::vec2 center = selection->getCenter();

	isSyncingTransformGui = true;
	transformX = center.x;
	transformY = center.y;
	transformRotation = selection->rotation;
	transformWidth = bounds.width;
	transformHeight = bounds.height;
	isSyncingTransformGui = false;
}

void Application::drawSidebarBackground() const {
	ofPushStyle();
	ofFill();
	ofSetColor(theme::sidebarColor);
	ofDrawRectangle(0, 0, gui.getWidth(), ofGetHeight());
	ofDrawRectangle(canvasRight(), 0, ofGetWidth() - canvasRight(), ofGetHeight());
	ofSetColor(theme::sidebarBorderColor);
	ofDrawLine(gui.getWidth(), 0, gui.getWidth(), ofGetHeight());
	ofDrawLine(canvasRight(), 0, canvasRight(), ofGetHeight());
	ofPopStyle();
}

void Application::drawCollapsedGuiButton() const {
	ofPushStyle();
	ofFill();
	ofSetColor(theme::panelColor);
	ofDrawRectangle(collapsedGuiButton);

	ofNoFill();
	ofSetColor(theme::accentColor);
	ofSetLineWidth(2);
	ofDrawRectangle(collapsedGuiButton);

	ofFill();
	ofSetColor(theme::textColor);
	ofDrawBitmapString(">", collapsedGuiButton.getPosition() + glm::vec3(collapsedGuiIconOffset, 0));
	ofPopStyle();
}

void Application::drawRecordingIndicator() const {
	glm::vec2 center(canvasRight() - recordingIndicatorRight, recordingIndicatorTop);

	ofPushStyle();
	ofFill();
	ofSetColor(255, 0, 0);
	ofDrawCircle(center, recordingIndicatorRadius);
	ofSetColor(255);
	ofDrawBitmapString("REC " + ofToString(exporter.frameCount), center + recordingLabelOffset);
	ofPopStyle();
}

CursorState Application::currentCursorState(const glm::vec2 & mouse) const {
	if (showGui && mouse.x <= canvasLeft()) return CursorState::Default;
	if (showGui && gui.getShape().inside(mouse)) return CursorState::Default;
	if (showGui && inspector.getShape().inside(mouse)) return CursorState::Default;
	if (!showGui && collapsedGuiButton.inside(mouse)) return CursorState::Default;
	if (showSceneTree && sceneTreePanel.hitTest(scene, mouse.x, mouse.y)) return CursorState::Hover;

	switch (toolType) {
	case ToolType::Rect:
	case ToolType::Line:
	case ToolType::Ellipse:
	case ToolType::Stars:
	case ToolType::Wave:
	case ToolType::FunkyCircles:
	case ToolType::Bezier:
	case ToolType::CatmullRom:
	case ToolType::Model3d:
	case ToolType::Primitive3d:
	case ToolType::Sprite:
		return CursorState::Crosshair;
	case ToolType::Point:
	case ToolType::Triangulation:
		return CursorState::Point;
	case ToolType::Select:
		break;
	}

	if (transformTool.isResizingSelection() || transformTool.isOverHandle(mouse.x, mouse.y)) {
		return CursorState::Resize;
	}
	if (isMouseButtonPressed && transformTool.hasSelection()) return CursorState::Move;
	if (scene.hitTest(mouse.x, mouse.y)) return CursorState::Hover;

	return CursorState::Default;
}

void Application::onColorChanged(ofColor & color) {
	lastActiveColor = color;
}

void Application::onStrokeColorChanged(ofColor & color) {
	for (SceneObject * object : transformTool.getSelection()) {
		if (auto * primitive = dynamic_cast<ScenePrimitive *>(object)) primitive->lineColor = color;
	}
}

void Application::onFillColorChanged(ofColor & color) {
	for (SceneObject * object : transformTool.getSelection()) {
		if (auto * primitive = dynamic_cast<ScenePrimitive *>(object)) {
			primitive->fillColor = color;
		} else if (auto * primitive3d = dynamic_cast<ScenePrimitive3d *>(object)) {
			primitive3d->color = color;
		}
	}
}

void Application::syncCheckerGui() {
	bool hasPrimitive = false;
	bool allCheckered = true;
	for (SceneObject * object : transformTool.getSelection()) {
		if (auto * primitive = dynamic_cast<ScenePrimitive3d *>(object)) {
			hasPrimitive = true;
			allCheckered = allCheckered && primitive->checkered;
		}
	}

	bool value = hasPrimitive ? allCheckered : checkerDefault;
	if (checkerTexture.get() == value) return;

	isSyncingCheckerGui = true;
	checkerTexture = value;
	isSyncingCheckerGui = false;
}

void Application::onCheckerTextureChanged(bool & enabled) {
	if (isSyncingCheckerGui) return;

	vector<unique_ptr<Command>> changes;
	bool hasPrimitive = false;
	for (SceneObject * object : transformTool.getSelection()) {
		auto * primitive = dynamic_cast<ScenePrimitive3d *>(object);
		if (!primitive) continue;
		hasPrimitive = true;
		if (primitive->checkered != enabled) {
			changes.push_back(make_unique<ValueCommand<bool>>(primitive->checkered, primitive->checkered, enabled));
		}
	}

	if (!hasPrimitive) {
		checkerDefault = enabled;
		return;
	}
	if (changes.empty()) return;

	if (changes.size() == 1) {
		history.execute(move(changes.front()));
	} else {
		history.execute(make_unique<CompositeCommand>(move(changes)));
	}
}

void Application::syncTextureFilterGui() {
	TextureFilter displayedFilter = textureFilterDefault;
	for (SceneObject * object : transformTool.getSelection()) {
		if (auto * primitive = dynamic_cast<ScenePrimitive3d *>(object)) {
			displayedFilter = primitive->textureFilter;
			break;
		}
	}

	textureFilterLabel = proceduralTexture::filterName(displayedFilter);
	const int displayedIndex = static_cast<int>(displayedFilter);
	if (textureFilterIndex.get() == displayedIndex) return;

	isSyncingTextureFilterGui = true;
	textureFilterIndex = displayedIndex;
	isSyncingTextureFilterGui = false;
}

void Application::onTextureFilterChanged(int & selectedIndex) {
	if (isSyncingTextureFilterGui) return;
	const TextureFilter selectedFilter = static_cast<TextureFilter>(selectedIndex);

	vector<unique_ptr<Command>> changes;
	bool hasPrimitive = false;
	for (SceneObject * object : transformTool.getSelection()) {
		auto * primitive = dynamic_cast<ScenePrimitive3d *>(object);
		if (!primitive) continue;
		hasPrimitive = true;
		if (primitive->textureFilter != selectedFilter) {
			changes.push_back(make_unique<ValueCommand<TextureFilter>>(
				primitive->textureFilter, primitive->textureFilter, selectedFilter));
		}
	}

	if (!hasPrimitive) {
		textureFilterDefault = selectedFilter;
		return;
	}

	if (changes.empty()) return;

	if (changes.size() == 1) {
		history.execute(move(changes.front()));
	} else {
		history.execute(make_unique<CompositeCommand>(move(changes)));
	}
}

template <typename T>
void assignCelParameter(const unordered_set<SceneObject *> & selection, T SceneObject3d::* member, const T & value, T & fallback) {
	bool hasPrimitive = false;
	for (SceneObject * object : selection) {
		auto * object3d = dynamic_cast<SceneObject3d *>(object);
		if (!object3d) continue;
		hasPrimitive = true;
		object3d->*member = value;
	}
	if (!hasPrimitive) fallback = value;
}

void Application::syncCelGui() {
	bool hasPrimitive = false;
	bool allCel = true;
	int displayedBands = celBandsDefault;
	float displayedAmbient = celAmbientDefault;
	float displayedOutline = celOutlineDefault;

	for (SceneObject * object : transformTool.getSelection()) {
		if (auto * object3d = dynamic_cast<SceneObject3d *>(object)) {
			if (!hasPrimitive) {
				displayedBands = object3d->celBands;
				displayedAmbient = object3d->celAmbient;
				displayedOutline = object3d->celOutline;
			}
			hasPrimitive = true;
			allCel = allCel && object3d->celShaded;
		}
	}

	const bool enabled = hasPrimitive ? allCel : celDefault;
	isSyncingCelGui = true;
	if (celShading.get() != enabled) celShading = enabled;
	if (celBands.get() != displayedBands) celBands = displayedBands;
	if (celAmbient.get() != displayedAmbient) celAmbient = displayedAmbient;
	if (celOutline.get() != displayedOutline) celOutline = displayedOutline;
	isSyncingCelGui = false;
}

void Application::onCelShadingChanged(bool & enabled) {
	if (isSyncingCelGui) return;

	vector<unique_ptr<Command>> changes;
	bool hasPrimitive = false;
	for (SceneObject * object : transformTool.getSelection()) {
		auto * object3d = dynamic_cast<SceneObject3d *>(object);
		if (!object3d) continue;
		hasPrimitive = true;
		if (object3d->celShaded != enabled) {
			changes.push_back(make_unique<ValueCommand<bool>>(object3d->celShaded, object3d->celShaded, enabled));
		}
	}

	if (!hasPrimitive) {
		celDefault = enabled;
		return;
	}
	if (changes.empty()) return;

	if (changes.size() == 1) {
		history.execute(move(changes.front()));
	} else {
		history.execute(make_unique<CompositeCommand>(move(changes)));
	}
}

void Application::onCelBandsChanged(int & bands) {
	if (isSyncingCelGui) return;
	assignCelParameter(transformTool.getSelection(), &SceneObject3d::celBands, bands, celBandsDefault);
}

void Application::onCelAmbientChanged(float & ambient) {
	if (isSyncingCelGui) return;
	assignCelParameter(transformTool.getSelection(), &SceneObject3d::celAmbient, ambient, celAmbientDefault);
}

void Application::onCelOutlineChanged(float & outline) {
	if (isSyncingCelGui) return;
	assignCelParameter(transformTool.getSelection(), &SceneObject3d::celOutline, outline, celOutlineDefault);
}

void Application::syncReliefGui() {
	bool hasObject = false;
	bool allRelief = true;
	int displayedColumns = reliefColumnsDefault;
	int displayedRows = reliefRowsDefault;
	float displayedMortar = reliefMortarDefault;

	for (SceneObject * object : transformTool.getSelection()) {
		if (auto * object3d = dynamic_cast<SceneObject3d *>(object)) {
			if (!hasObject) {
				displayedColumns = object3d->reliefColumns;
				displayedRows = object3d->reliefRows;
				displayedMortar = object3d->reliefMortar;
			}
			hasObject = true;
			allRelief = allRelief && object3d->relief;
		}
	}

	const bool enabled = hasObject ? allRelief : reliefDefault;
	isSyncingReliefGui = true;
	if (reliefEnabled.get() != enabled) reliefEnabled = enabled;
	if (reliefColumns.get() != displayedColumns) reliefColumns = displayedColumns;
	if (reliefRows.get() != displayedRows) reliefRows = displayedRows;
	if (reliefMortar.get() != displayedMortar) reliefMortar = displayedMortar;
	isSyncingReliefGui = false;
}

void Application::onReliefChanged(bool & enabled) {
	if (isSyncingReliefGui) return;

	vector<unique_ptr<Command>> changes;
	bool hasObject = false;
	for (SceneObject * object : transformTool.getSelection()) {
		auto * object3d = dynamic_cast<SceneObject3d *>(object);
		if (!object3d) continue;
		hasObject = true;
		if (object3d->relief != enabled) {
			changes.push_back(make_unique<ValueCommand<bool>>(object3d->relief, object3d->relief, enabled));
		}
	}

	if (!hasObject) {
		reliefDefault = enabled;
		return;
	}
	if (changes.empty()) return;

	if (changes.size() == 1) {
		history.execute(move(changes.front()));
	} else {
		history.execute(make_unique<CompositeCommand>(move(changes)));
	}
}

void Application::onReliefColumnsChanged(int & columns) {
	if (isSyncingReliefGui) return;
	assignCelParameter(transformTool.getSelection(), &SceneObject3d::reliefColumns, columns, reliefColumnsDefault);
}

void Application::onReliefRowsChanged(int & rows) {
	if (isSyncingReliefGui) return;
	assignCelParameter(transformTool.getSelection(), &SceneObject3d::reliefRows, rows, reliefRowsDefault);
}

void Application::onReliefMortarChanged(float & mortar) {
	if (isSyncingReliefGui) return;
	assignCelParameter(transformTool.getSelection(), &SceneObject3d::reliefMortar, mortar, reliefMortarDefault);
}

void Application::keyPressed(ofKeyEventArgs & args) {
	if (args.key == OF_KEY_LEFT || args.key == OF_KEY_RIGHT) {
		rotateSelectedModels(args.key == OF_KEY_LEFT ? -rotationStep : rotationStep);
		return;
	}

	if (args.key == OF_KEY_UP || args.key == OF_KEY_DOWN) {
		float step = depthStep;
		moveSelectedModelsDepth(args.key == OF_KEY_UP ? step : -step);
		return;
	}

	if (args.isRepeat) return;

	cameraController.keyPressed(args.key);

	switch (args.key) {
	case 'u':
		showGui = !showGui;
		ofLog() << "<toggle ui: " << showGui << ">";
		break;

	case 'i':
		showSceneTree = !showSceneTree;
		ofLog() << "<toggle scene tree: " << showSceneTree << ">";
		break;

	case 'r':
		onRecordPressed();
		break;

	case '1':
		setToolType(ToolType::Select);
		break;
	case '2':
		setToolType(ToolType::Rect);
		break;
	case '3':
		setToolType(ToolType::Line);
		break;
	case '4':
		setToolType(ToolType::Point);
		break;
	case '5':
		setToolType(ToolType::Ellipse);
		break;
	case 'q':
		this->toggleBoundingBoxes();
		break;
	case 'm':
		if (toolType == ToolType::Model3d) {
			selectNextModel();
		} else if (!currentModelId.empty()) {
			setToolType(ToolType::Model3d);
		} else {
			ofLog() << "<aucun modele 3d importe>";
		}
		break;
	case '6':
		setToolType(ToolType::Stars);
		break;
	case '7':
		setToolType(ToolType::Wave);
		break;
	case '8':
		setToolType(ToolType::FunkyCircles);
		break;
	case '9':
		if (toolType == ToolType::Primitive3d) {
			selectPrimitive3d(static_cast<Primitive3dType>((static_cast<int>(currentPrimitive3d) + 1) % 6));
		} else {
			selectPrimitive3d(currentPrimitive3d);
		}
		break;
	case 'b':
		setToolType(ToolType::Bezier);
		break;
	case 'k':
		setToolType(ToolType::CatmullRom);
		break;
	case 't':
		setToolType(ToolType::Triangulation);
		break;
	case 'n':
		if (spriteLibrary.animations().empty()) {
			ofLog() << "<aucune feuille de sprites chargee>";
		} else if (toolType == ToolType::Sprite) {
			selectSpriteAnimation((currentSpriteIndex + 1) % spriteLibrary.animations().size());
		} else {
			selectSpriteAnimation(currentSpriteIndex);
		}
		break;

	case 'z':
	case 26:
		if (ofGetKeyPressed(OF_KEY_CONTROL) || args.key == 26) {
			transformTool.clearSelection();
			history.undo();
			syncColorReferences();
		}
		break;

	case 'y':
	case 25:
		if (ofGetKeyPressed(OF_KEY_CONTROL) || args.key == 25) {
			transformTool.clearSelection();
			history.redo();
			syncColorReferences();
		}
		break;

	case OF_KEY_DEL:
	case OF_KEY_BACKSPACE:
		if (toolType == ToolType::CatmullRom && catmullRomTool.isActive()) {
			catmullRomTool.removeLastPoint();
		} else if (toolType == ToolType::Triangulation && triangulationTool.hasPoints()) {
			triangulationTool.removeLastPoint();
		} else if (transformTool.hasSelection()) {
			deleteSelectedObject();
		} else {
			removeSelectedPaletteColor();
		}
		break;

	case OF_KEY_RETURN:
		if (toolType == ToolType::CatmullRom && catmullRomTool.isActive()) {
			if (auto curve = catmullRomTool.commit(strokeColor.get(), strokeWeight,
				shapeLabel(ToolType::CatmullRom))) {
					history.execute(make_unique<AddObjectCommand>(&scene, move(curve)));
				}
				break;
		}

		if (toolType == ToolType::Triangulation) {
			commitTriangulation();
			break;
		}
		palette.push_back(lastActiveColor);
		ofLog() << "<added color: " << lastActiveColor << ">";
		break;
	case 'c':
		resetCamera();
		break;
	case 'f':
		onFocusPressed();
		break;
	case OF_KEY_F1:
	case OF_KEY_F2:
	case OF_KEY_F3:
	case OF_KEY_F4:
	case OF_KEY_F5:
	case OF_KEY_F6:
		isolateSelection();
		selectCamera(static_cast<size_t>(args.key - OF_KEY_F1));
		break;
	case '0':
		showWholeScene();
		break;
	case 'p':
		cameraOrtho = !cameraOrtho;
		break;
	}
}

void Application::keyReleased(ofKeyEventArgs & args) {
	cameraController.keyReleased(args.key);
}

void Application::deleteSelectedObject() {
	auto toRemove = transformTool.getSelection();
	ofLog() << "<deleted objects: " << toRemove.size() << ">";
	transformTool.clearSelection();
	history.execute(make_unique<RemoveObjectsCommand>(&scene, toRemove));
}

void Application::setToolType(ToolType mode) {
	toolType = mode;
	transformTool.clearSelection();
	isMouseButtonPressed = false;
	bezierStrokeTool.cancel();
	catmullRomTool.cancel();
	triangulationTool.cancel();
}

void Application::removeSelectedPaletteColor() {

	for (const auto & preview : palettePreviews) {
		int index = preview.selectedIndex;
		if (index < 0 || index >= static_cast<int>(palette.size())) continue;

		palette.erase(palette.begin() + index);
		ofLog() << "<deleted color at index: " << index << ">";
		break;
	}

	clearPaletteSelection();
}

void Application::clearPaletteSelection() {
	for (auto & preview : palettePreviews) {
		preview.selectedIndex = -1;
	}
}

void Application::mousePressed(int x, int y, int button) {
	if (button != OF_MOUSE_BUTTON_LEFT) {
		cameraController.mousePressed(x, y, button, isOverUi(x, y));
		return;
	}

	if (!showGui && collapsedGuiButton.inside(x, y)) {
		showGui = true;
		return;
	}

	if (showGui && isOverScrollbarThumb(x, y)) {
		isDraggingScrollbar = true;

		float trackHeight = static_cast<float>(ofGetHeight());
		float contentHeight = max(sidebarContentHeight(), trackHeight);
		float thumbHeight = ofClamp(trackHeight * (trackHeight / contentHeight), 20.0f, trackHeight);
		float thumbY = (scrollOffset / maxScroll) * (trackHeight - thumbHeight);

		scrollbarDragOffsetY = y - thumbY;
		return;
	}

	if (showGui && x <= canvasLeft()) return;

	if (showGui) {
		string clicked = modelListPanel.hitTest(modelLibrary.ids(), modelListOrigin(), gui.getWidth(), x, y);
		if (!clicked.empty()) {
			currentModelId = clicked;
			setToolType(ToolType::Model3d);
			return;
		}
	}

	bool additive = ofGetKeyPressed(OF_KEY_SHIFT) || ofGetKeyPressed(OF_KEY_CONTROL);

	if (showSceneTree) {
		if (SceneObject * clicked = sceneTreePanel.hitTest(scene, x, y)) {
			if (toolType != ToolType::Select) setToolType(ToolType::Select);
			transformTool.select(clicked, additive);
			return;
		}
	}

	if (toolType == ToolType::CatmullRom) {
		catmullRomTool.addPoint(glm::vec2(x, y));
		return;
	}

	isMouseButtonPressed = true;

	if (toolType == ToolType::Select) {
		transformTool.mousePressed(scene, x, y, additive);
		return;
	}

	mousePressPos = mouseCurrentPos = glm::vec2(x, y);
	if (toolType == ToolType::Bezier) {
		bezierStrokeTool.begin(mousePressPos, fillColor, strokeColor, strokeWeight,
			shapeLabel(ToolType::Bezier));
	}
}

void Application::mouseDragged(int x, int y, int button) {
	if (isDraggingScrollbar) {
		setScrollFromThumbY(static_cast<float>(y));
		return;
	}
	if (button != OF_MOUSE_BUTTON_LEFT) {
		cameraController.mouseDragged(x, y, button);
		return;
	}

	if (!isMouseButtonPressed) return;

	if (toolType == ToolType::Select) {
		transformTool.mouseDragged(x, y);
		return;
	}
	mouseCurrentPos = glm::vec2(x, y);
	if (toolType == ToolType::Bezier) {
		bezierStrokeTool.extend(mouseCurrentPos);
	}
}

void Application::mouseReleased(int x, int y, int button) {
	if (isDraggingScrollbar) {
		isDraggingScrollbar = false;
		return;
	}
	if (button != OF_MOUSE_BUTTON_LEFT) {
		cameraController.mouseReleased(x, y, button);
		return;
	}

	if (!isMouseButtonPressed) return;
	isMouseButtonPressed = false;

	if (toolType == ToolType::Select) {
		transformTool.mouseReleased(scene);
		return;
	}
	mouseCurrentPos = glm::vec2(x, y);
	if (toolType == ToolType::Bezier) {
		if (auto curve = bezierStrokeTool.commit(mouseCurrentPos)) {
			history.execute(make_unique<AddObjectCommand>(&scene, move(curve)));
		}
		return;
	}

	if (toolType == ToolType::Model3d) {
		addModel();
		return;
	}

	if (toolType == ToolType::Primitive3d) {
		addPrimitive3d();
		return;
	}

	if (toolType == ToolType::Sprite) {
		addSprite();
		return;
	}

	if (toolType == ToolType::Triangulation) {
		triangulationTool.addPoint(mouseCurrentPos);
		return;
	}

	addVectorShape();
}

void Application::mouseScrolled(int x, int y, float scrollX, float scrollY) {
	if (showGui && x < canvasLeft()) {
		scrollOffset = ofClamp(scrollOffset - scrollY * scrollSpeed, 0.0f, maxScroll);
		return;
	}
	if (isOverUi(x, y)) return;

	if (ofGetKeyPressed(OF_KEY_ALT) && scrollY != 0.f) {
		float step = depthStep;
		if (moveSelectedModelsDepth(scrollY > 0.f ? step : -step)) return;
	}
	cameraController.mouseScrolled(scrollY);
}

void Application::onResetPressed() {
	if (exporter.isRecording) exporter.stop();
	setToolType(ToolType::Select);
	scene.clear();
	histogram.reset();
	histogramRequested = false;
	history.clear();
	syncColorReferences();

	backgroundColor = defaults::defaultBackgroundColor;
	strokeColor = defaults::defaultStrokeColor;
	fillColor = defaults::defaultFillColor;
	strokeWeight = defaults::defaultStrokeWeight;
	checkerDefault = true;
	textureFilterDefault = TextureFilter::None;
	textureFilterIndex = 0;
	checkerTexture = true;
	celDefault = false;
	celBandsDefault = SceneObject3d::defaultCelBands;
	celAmbientDefault = SceneObject3d::defaultCelAmbient;
	celOutlineDefault = SceneObject3d::defaultCelOutline;
	celShading = false;
	celBands = celBandsDefault;
	celAmbient = celAmbientDefault;
	celOutline = celOutlineDefault;
	reliefDefault = false;
	reliefColumnsDefault = SceneObject3d::defaultReliefColumns;
	reliefRowsDefault = SceneObject3d::defaultReliefRows;
	reliefMortarDefault = SceneObject3d::defaultReliefMortar;
	reliefEnabled = false;
	reliefColumns = reliefColumnsDefault;
	reliefRows = reliefRowsDefault;
	reliefMortar = reliefMortarDefault;

	resetVariantGui();
	resetLights();

	palette = defaults::defaultPalette();
	clearPaletteSelection();

	ofLog() << "button pressed>";
}

void Application::onImportPressed() {
	ofFileDialogResult result = ofSystemLoadDialog("Choisir une image");
	if (!result.bSuccess) return;

	auto image = SceneImage::load(result.getPath());
	if (!image) return;

	float offset = importCascadeOffset * (scene.size() % importCascadeSteps);
	image->position = { canvasLeft() + importMarginLeft + offset, importTop + offset };
	history.execute(make_unique<AddObjectCommand>(&scene, move(image)));
}

void Application::onRecordPressed() {
	exporter.fps = exportFps;
	exporter.duration = exportDuration;
	exporter.toggle();
}

void Application::onHistogramPressed() {
	histogramRequested = true;
}

void Application::onFocusPressed() {
	const auto & selected = transformTool.getSelection();
	if (selected.size() == 1) {
		if (auto * model = dynamic_cast<SceneModel3d *>(*selected.begin())) {
			activeCamera().focusOnObject(model);
			return;
		}
	}
	frameCameraOnObject();
}

void Application::onImportModelPressed() {
	ofFileDialogResult result = ofSystemLoadDialog("Choisir un modele 3D", false, ofToDataPath("models", true));
	if (!result.bSuccess) return;

	string id = ofFilePath::getBaseName(result.getPath());
	if (!modelLibrary.load(id, result.getPath())) return;

	currentModelId = id;
	setToolType(ToolType::Model3d);
}

void Application::onTransformChanged(float &) {
	if (isSyncingTransformGui) return;

	const auto & selected = transformTool.getSelection();
	if (selected.size() != 1) return;
	SceneObject * selection = *selected.begin();
	if (transformEditTarget != selection) {
		commitTransformChanges();
		transformEditTarget = selection;
		transformEditStart = TransformState::of(*selection);
	}

	ofRectangle bounds = selection->getBounds();
	float width = selection->isResizable() ? max(SceneObject::minSize, transformWidth.get()) : bounds.width;
	float height = selection->isResizable() ? max(SceneObject::minSize, transformHeight.get()) : bounds.height;
	if (selection->isSquare()) {
		float side = width != bounds.width ? width : height;
		width = side;
		height = side;
	}
	bool widthChanged = width != bounds.width;
	bool heightChanged = height != bounds.height;
	bounds.setFromCenter(transformX, transformY, width, height);
	selection->setBounds(bounds);

	if (selection->isRotatable()) {
		selection->rotation = transformRotation;
	}
	transformTool.fitInCanvas(*selection, widthChanged, heightChanged);
}

void Application::commitTransformChanges() {
	if (!transformEditTarget) return;
	TransformState current = TransformState::of(*transformEditTarget);
	if (current != transformEditStart) {
		history.push(make_unique<TransformCommand>(transformEditTarget, transformEditStart, current));
	}
	transformEditTarget = nullptr;
}

void Application::windowResized(int w, int h) {
	ofLog() << "<app::windowResized: (" << w << ", " << h << ")>";
	placeInspector();
}

unique_ptr<ScenePrimitive> Application::makeShape(ToolType type, const glm::vec2 & start,
	 const glm::vec2 & end) const {
	unique_ptr<ScenePrimitive> shape;

	switch (type) {
	case ToolType::Line:
		shape = make_unique<ScenePrimitiveLine>();
		shape->SceneObject::position = start;
		shape->size = end;
		shape->filled = false;
		break;
	case ToolType::Point:
		shape = make_unique<ScenePrimitivePoint>();
		shape->SceneObject::position = start;
		shape->size = end;
		shape->filled = false;
		break;
	case ToolType::Rect:
		shape = make_unique<ScenePrimitiveRect>();
		shape->SceneObject::position = glm::min(start, end);
		shape->size = glm::abs(end - start);
		break;
	case ToolType::Ellipse:
		shape = make_unique<ScenePrimitiveEllipse>();
		shape->SceneObject::position = (start + end) * 0.5f;
		shape->size = glm::abs(end - start);
		break;
	case ToolType::Stars:
		shape = make_unique<SceneShapeStars>();
		shape->SceneObject::position = (start + end) * 0.5f;
		shape->size = glm::abs(end - start);
		break;
	case ToolType::Wave:
		shape = make_unique<SceneShapeWave>();
		shape->SceneObject::position = (start + end) * 0.5f;
		shape->size = glm::abs(end - start);
		break;
	case ToolType::FunkyCircles:
		shape = make_unique<SceneShapeFunkyCircles>();
		shape->SceneObject::position = (start + end) * 0.5f;
		shape->size = glm::abs(end - start);
		break;
	case ToolType::Bezier:
	case ToolType::CatmullRom:
	case ToolType::Model3d:
	case ToolType::Primitive3d:
	case ToolType::Sprite:
	case ToolType::Triangulation:
	case ToolType::Select:
		return nullptr;
	}

	shape->name = shapeLabel(type);
	applyDrawStyle(*shape);
	return shape;
}

void Application::addVectorShape() {
	if (!isLargeEnough(toolType, mousePressPos, mouseCurrentPos)) return;

	if (auto shape = makeShape(toolType, mousePressPos, mouseCurrentPos)) {
		history.execute(make_unique<AddObjectCommand>(&scene, move(shape)));
	}
}

void Application::commitTriangulation() {
	auto mesh = triangulationTool.commit();
	if (!mesh) {
		ofLog() << "<triangulation: il faut au moins 3 sommets non colineaires>";
		return;
	}
	mesh->name = shapeLabel(ToolType::Triangulation);
	applyDrawStyle(*mesh);
	ofLog() << "<triangulation: " << mesh->vertexCount() << " sommets, "
		<< mesh->triangleCount() << " triangles>";
	history.execute(make_unique<AddObjectCommand>(&scene, move(mesh)));
}

void Application::applyDrawStyle(ScenePrimitive & primitive) const {
	primitive.fillColor = fillColor;
	primitive.lineColor = strokeColor;
	primitive.lineWidth = strokeWeight;
}

unique_ptr<SceneModel3d> Application::makeModel(const glm::vec2 & start, const glm::vec2 & end) const {
	auto model = modelLibrary.get(currentModelId);
	if (!model) return nullptr;

	glm::vec2 worldStart = activeCamera().screenToPlane(start, 0.f);
	glm::vec2 worldEnd = activeCamera().screenToPlane(end, 0.f);
	glm::vec2 extent = glm::abs(worldEnd - worldStart);
	glm::vec2 center = (worldStart + worldEnd) * 0.5f;
	float footprint = max(extent.x, extent.y);
	if (glm::length(end - start) < minShapeSize) footprint = defaults::defaultModelSize;

	auto instance = make_unique<SceneModel3d>(currentModelId, model, center, footprint, currentVariant);
	instance->camera = &activeCamera();
	instance->celShaded = celDefault;
	instance->celBands = celBandsDefault;
	instance->celAmbient = celAmbientDefault;
	instance->celOutline = celOutlineDefault;
	instance->materialIndex = materialDefault;
	instance->relief = reliefDefault;
	instance->reliefColumns = reliefColumnsDefault;
	instance->reliefRows = reliefRowsDefault;
	instance->reliefMortar = reliefMortarDefault;
	return instance;
}

void Application::addModel() {
	if (auto instance = makeModel(mousePressPos, mouseCurrentPos)) {
		history.execute(make_unique<AddObjectCommand>(&scene, move(instance)));
	}
}

void Application::selectNextModel() {
	auto ids = modelLibrary.ids();
	if (ids.empty()) return;

	auto it = find(ids.begin(), ids.end(), currentModelId);
	size_t next = (it == ids.end()) ? 0 : (it - ids.begin() + 1) % ids.size();
	currentModelId = ids[next];
	setToolType(ToolType::Model3d);
	ofLog() << "<model: " << currentModelId << ">";
}

void Application::toggleBoundingBoxes() {
	for (auto & object : scene.getObjects()) {
		if (auto * model = dynamic_cast<SceneModel3d *>(object.get())) {
			model->bShowBoundingBox = !model->bShowBoundingBox;
		}
	}
}

bool Application::moveSelectedModelsDepth(float delta) {
	vector<DepthCommand::Change> changes;
	for (SceneObject * object : transformTool.getSelection()) {
		if (auto * model = dynamic_cast<SceneObject3d *>(object)) {
			float newDepth = ofClamp(model->depth + delta, -depthLimit, depthLimit);
			if (newDepth != model->depth) {
				changes.push_back({ model, model->depth, newDepth });
			}
		}
	}

	sort(changes.begin(), changes.end(),
		[](const DepthCommand::Change & a, const DepthCommand::Change & b) { return a.model < b.model; });

	bool hadModels = !changes.empty();
	if (!hadModels) {
		for (SceneObject * object : transformTool.getSelection()) {
			if (dynamic_cast<SceneObject3d *>(object)) return true;
		}
		return false;
	}

	for (auto & c : changes) c.model->depth = c.newDepth;

	auto * last = dynamic_cast<DepthCommand *>(history.lastUndo());
	if (!last || history.canRedo() || !last->tryMerge(changes)) {
		history.push(make_unique<DepthCommand>(move(changes)));
	}
	ofLog() << "<profondeur: " << delta << ">";
	return true;
}

void Application::rotateSelectedModels(float degrees) {
	vector<unique_ptr<Command>> changes;

	for (SceneObject * object : transformTool.getSelection()) {
		auto * object3d = dynamic_cast<SceneObject3d *>(object);
		if (!object3d) continue;
		float * rotationY = &object3d->rotationY;

		float newValue = fmod(*rotationY + degrees, 360.0f);
		changes.push_back(make_unique<RotateYCommand>(*rotationY, *rotationY, newValue));
	}

	if (changes.empty()) return;

	if (changes.size() == 1) {
		history.execute(move(changes.front()));
	} else {
		history.execute(make_unique<CompositeCommand>(move(changes)));
	}
}

unique_ptr<ScenePrimitive3d> Application::makePrimitive3d(const glm::vec2 & start, const glm::vec2 & end) const {
	unique_ptr<ScenePrimitive3d> primitive;

	switch (currentPrimitive3d) {
	case Primitive3dType::Cube:
		primitive = make_unique<ScenePrimitiveCube>();
		break;
	case Primitive3dType::Sphere:
		primitive = make_unique<ScenePrimitiveSphere>();
		break;
	case Primitive3dType::Cylinder:
		primitive = make_unique<ScenePrimitiveCylinder>();
		break;
	case Primitive3dType::Cone:
		primitive = make_unique<ScenePrimitiveCone>();
		break;
	case Primitive3dType::BezierSurface:
		primitive = make_unique<ScenePrimitiveBezierSurface>();
		break;
	case Primitive3dType::CoonsSurface:
		primitive = make_unique<ScenePrimitiveCoonsSurface>();
		break;
	}

	if (auto * surface = dynamic_cast<SceneParametricSurface *>(primitive.get())) {
		surface->amplitude = surfaceDefault.amplitude;
		surface->resolution = surfaceDefault.resolution;
		surface->showControlNet = surfaceDefault.showControlNet;
	}

	glm::vec2 worldStart = activeCamera().screenToPlane(start, 0.f);
	glm::vec2 worldEnd = activeCamera().screenToPlane(end, 0.f);
	glm::vec2 extent = glm::abs(worldEnd - worldStart);
	float footprint = max(extent.x, extent.y);
	if (glm::length(end - start) < minShapeSize) footprint = defaults::defaultModelSize;

	primitive->size = { footprint, footprint };
	primitive->position = (worldStart + worldEnd) * 0.5f - primitive->size * 0.5f;
	primitive->camera = &activeCamera();
	primitive->name = primitive3dLabel(currentPrimitive3d);
	primitive->color = fillColor;
	primitive->checkered = checkerDefault;
	primitive->textureFilter = textureFilterDefault;
	primitive->celShaded = celDefault;
	primitive->celBands = celBandsDefault;
	primitive->celAmbient = celAmbientDefault;
	primitive->celOutline = celOutlineDefault;
	primitive->materialIndex = materialDefault;
	primitive->relief = reliefDefault;
	primitive->reliefColumns = reliefColumnsDefault;
	primitive->reliefRows = reliefRowsDefault;
	primitive->reliefMortar = reliefMortarDefault;
	return primitive;
}


void Application::addPrimitive3d() {
	history.execute(make_unique<AddObjectCommand>(&scene, makePrimitive3d(mousePressPos, mouseCurrentPos)));
}

void Application::selectPrimitive3d(Primitive3dType type) {
	currentPrimitive3d = type;
	setToolType(ToolType::Primitive3d);
	ofLog() << "<primitive 3d: " << primitive3dLabel(type) << ">";
}

void Application::setupCameraGui() {
	groupCamera.setup("cameras");
	groupCamera.add(cameraSelector.set("camera active (F1-F6)", 1, 1, static_cast<int>(cameraCount)));
	cameraNameLabel.set("vue", cameras[0].getName());
	cameraNameLabelGui.setup(cameraNameLabel);
	groupCamera.add(&cameraNameLabelGui);
	guiListeners.push(cameraSelector.newListener(this, &Application::onCameraSelectorChanged));
	groupCamera.add(cameraFov.set("champ de vision (deg)", SceneCamera::DEFAULT_FOV, 10.f, 120.f));
	groupCamera.add(cameraNear.set("plan proche", SceneCamera::DEFAULT_NEAR, 0.1f, 3000.f));
	groupCamera.add(cameraFar.set("plan eloigne", SceneCamera::DEFAULT_FAR, 10.f, 20000.f));
	groupCamera.add(cameraOrtho.set("orthographique (p)", false));

	resetCameraButton.setup("reinitialiser la camera (c)");
	listenToButton(resetCameraButton, &Application::resetCamera);
	groupCamera.add(&resetCameraButton);

	frameCameraButton.setup("centrer sur l'objet (f)");
	listenToButton(frameCameraButton, &Application::onFocusPressed);
	groupCamera.add(&frameCameraButton);

	showAllButton.setup("afficher toute la scene (0)");
	listenToButton(showAllButton, &Application::showWholeScene);
	groupCamera.add(&showAllButton);

	gui.add(&groupCamera);
}

void Application::setupLightGui() {
	resetLights();

	groupLights.setup("lumieres");
	groupLights.add(lightSelector.set("lumiere a editer", 1, 1, static_cast<int>(scene.lighting.lights.size())));
	lightNameLabel.set("nom", "");
	lightNameLabelGui.setup(lightNameLabel);
	groupLights.add(&lightNameLabelGui);

	groupLights.add(lightEnabled.set("allumee", true));
	groupLights.add(lightType.set("type (0 a 3)", 0, 0, SceneLight::typeCount - 1));
	lightTypeLabel.set("type", "");
	lightTypeLabelGui.setup(lightTypeLabel);
	groupLights.add(&lightTypeLabelGui);

	groupLights.add(lightColor.set("couleur", ofColor::white, ofColor(0, 0), ofColor(255, 255)));
	groupLights.add(lightPosition.set("position", glm::vec3(0), glm::vec3(-2000), glm::vec3(4000)));
	groupLights.add(lightTarget.set("cible (orientation)", glm::vec3(0), glm::vec3(-2000), glm::vec3(4000)));

	groupLights.add(lightConstant.set("attenuation constante", 1.0f, 0.1f, 5.0f));
	groupLights.add(lightLinear.set("attenuation lineaire", 0.0f, 0.0f, 0.01f));
	groupLights.add(lightQuadratic.set("attenuation quadratique", 0.0f, 0.0f, 0.00005f));

	groupLights.add(lightSpotAngle.set("projecteur : angle (deg)", 30.0f, 1.0f, 90.0f));
	groupLights.add(lightSpotConcentration.set("projecteur : concentration", 2.0f, 0.0f, 128.0f));

	groupLights.add(showLightGizmos.set("afficher les reperes", true));

	loadLightToGui(0);
	gui.add(&groupLights);
}

void Application::resetLights() {
	scene.lighting.setupDefaults(glm::vec3(ofGetWidth() * 0.5f, ofGetHeight() * 0.5f, 0.0f));
	loadedLightIndex = -1;
}

int Application::selectedLightIndex() const {
	const int count = static_cast<int>(scene.lighting.lights.size());
	return count == 0 ? -1 : std::clamp(lightSelector.get() - 1, 0, count - 1);
}

void Application::loadLightToGui(int index) {
	if (index < 0 || index >= static_cast<int>(scene.lighting.lights.size())) return;
	const SceneLight & light = scene.lighting.lights[index];

	lightNameLabel = light.name;
	lightEnabled = light.enabled;
	lightType = static_cast<int>(light.type);
	lightColor = light.color;
	lightPosition = light.position;
	lightTarget = light.target;
	lightConstant = light.constant;
	lightLinear = light.linear;
	lightQuadratic = light.quadratic;
	lightSpotAngle = light.spotAngle;
	lightSpotConcentration = light.spotConcentration;
	loadedLightIndex = index;
}

void Application::syncLightGui() {
	const int index = selectedLightIndex();
	if (index < 0) return;

	if (index != loadedLightIndex) {
		loadLightToGui(index);
	} else {
		SceneLight & light = scene.lighting.lights[index];
		light.enabled = lightEnabled;
		light.type = static_cast<LightType>(std::clamp(lightType.get(), 0, SceneLight::typeCount - 1));
		light.color = lightColor;
		light.position = lightPosition;
		light.target = lightTarget;
		light.constant = lightConstant;
		light.linear = lightLinear;
		light.quadratic = lightQuadratic;
		light.spotAngle = lightSpotAngle;
		light.spotConcentration = lightSpotConcentration;
	}

	const string label = SceneLight::typeLabel(scene.lighting.lights[index].type);
	if (lightTypeLabel.get() != label) lightTypeLabel = label;
}

void Application::setupMaterialGui() {
	groupMaterials.setup("materiaux");
	groupMaterials.add(materialSelector.set("materiau", materialLibrary::defaultIndex, 0, materialLibrary::count() - 1));
	materialNameLabel.set("actif", materialLibrary::get(materialLibrary::defaultIndex).name);
	materialNameLabelGui.setup(materialNameLabel);
	groupMaterials.add(&materialNameLabelGui);
	groupMaterials.add(materialsEnabled.set("activer les materiaux", true));
	guiListeners.push(materialSelector.newListener(this, &Application::onMaterialChanged));
	guiListeners.push(materialsEnabled.newListener(this, &Application::onMaterialsEnabledChanged));
	gui.add(&groupMaterials);
}

void Application::onMaterialsEnabledChanged(bool & enabled) {
	materialLibrary::enabled() = enabled;
}

void Application::syncMaterialGui() {
	int displayedIndex = materialDefault;
	for (SceneObject * object : transformTool.getSelection()) {
		if (auto * object3d = dynamic_cast<SceneObject3d *>(object)) {
			displayedIndex = object3d->materialIndex;
			break;
		}
	}

	const string & name = materialLibrary::get(displayedIndex).name;
	if (materialNameLabel.get() != name) materialNameLabel = name;
	if (materialSelector.get() == displayedIndex) return;

	isSyncingMaterialGui = true;
	materialSelector = displayedIndex;
	isSyncingMaterialGui = false;
}

void Application::onMaterialChanged(int & index) {
	if (isSyncingMaterialGui) return;

	vector<unique_ptr<Command>> changes;
	bool has3d = false;
	for (SceneObject * object : transformTool.getSelection()) {
		auto * object3d = dynamic_cast<SceneObject3d *>(object);
		if (!object3d) continue;
		has3d = true;
		if (object3d->materialIndex != index) {
			changes.push_back(make_unique<ValueCommand<int>>(object3d->materialIndex, object3d->materialIndex, index));
		}
	}

	if (!has3d) {
		materialDefault = index;
		return;
	}
	if (changes.empty()) return;

	if (changes.size() == 1) {
		history.execute(move(changes.front()));
	} else {
		history.execute(make_unique<CompositeCommand>(move(changes)));
	}
}

void Application::setupSkyboxGui() {
	groupSkybox.setup("ciel");
	groupSkybox.add(skyboxEnabled.set("activer", false));

	const size_t count = renderer.getSkyboxCatalog().size();
	const int lastIndex = std::max(0, static_cast<int>(count) - 1);
	if (count >= 2) {
		groupSkybox.add(skyboxIndex.set("environnement", 0, 0, lastIndex));
		guiListeners.push(skyboxIndex.newListener(this, &Application::onSkyboxIndexChanged));
	}

	skyboxFileLabel.set("fichier", "");
	skyboxFileLabelGui.setup(skyboxFileLabel);
	groupSkybox.add(&skyboxFileLabelGui);

	syncSkyboxSliderBounds();
	syncSkyboxFileLabel();

	gui.add(&groupSkybox);
}

void Application::syncSkyboxSliderBounds() {
	const int lastIndex = std::max(0, static_cast<int>(renderer.getSkyboxCatalog().size()) - 1);
	if (lastIndex < 1) {
		return;
	}
	skyboxIndex.setMin(0);
	skyboxIndex.setMax(lastIndex);
	if (static_cast<int>(skyboxIndex) > lastIndex) {
		skyboxIndex = lastIndex;
	}
}

void Application::onSkyboxIndexChanged(int & /*value*/) {
	syncSkyboxFileLabel();
}

void Application::syncSkyboxFileLabel() {
	const SkyboxCatalog & catalog = renderer.getSkyboxCatalog();
	if (catalog.size() == 0) {
		skyboxFileLabel = "(aucun dans data/skybox/)";
		return;
	}
	const int index = ofClamp(skyboxIndex, 0, static_cast<int>(catalog.size()) - 1);
	skyboxFileLabel = catalog.label(index);
}

void Application::setupDeferredGui() {
	groupDeferred.setup("rendu en differe");
	groupDeferred.add(deferredEnabled.set("activer", false));
	gui.add(&groupDeferred);
}

void Application::setupDepthOfFieldGui() {
	groupDepthOfField.setup("profondeur de champ");
	groupDepthOfField.add(depthOfFieldEnabled.set("activer", false));
	groupDepthOfField.add(focusDistance.set("distance nette", activeCamera().getRadius(), 1.0f, 5000.0f));
	groupDepthOfField.add(focusRange.set("zone nette", 200.0f, 10.0f, 2000.0f));
	groupDepthOfField.add(maxBlur.set("flou maximal (px)", 8.0f, 0.0f, 20.0f));
	gui.add(&groupDepthOfField);
}

void Application::setupRayTracingGui() {
	groupRayTracing.setup("lancer de rayons");
	groupRayTracing.add(rayTracingEnabled.set("activer", false));
	groupRayTracing.add(rayTracingShadows.set("ombres portees", true));
	groupRayTracing.add(rayTracingFloor.set("sol", true));
	groupRayTracing.add(rayTracingReflections.set("reflexion", true));
	groupRayTracing.add(rayTracingRefractions.set("refraction", true));
	groupRayTracing.add(rayTracingBounces.set("rebonds max", 4, 1, 5));
	groupRayTracing.add(rayTracingObjectReflectivity.set("reflectivite objets", 0.3f, 0.0f, 1.0f));
	groupRayTracing.add(rayTracingFloorReflectivity.set("reflectivite sol", 0.25f, 0.0f, 1.0f));
	gui.add(&groupRayTracing);
}

void Application::setupSdfGui() {
	groupSdf.setup("raymarching (SDF)");
	groupSdf.add(sdfEnabled.set("activer", false));
	groupSdf.add(sdfSize.set("taille", 120.0f, 20.0f, 400.0f));
	groupSdf.add(sdfBlend.set("fusion", 0.0f, 0.0f, 1.0f));
	groupSdf.add(sdfAnimate.set("animer", true));
	gui.add(&groupSdf);
}

void Application::resetCamera() {
	cameraFov = SceneCamera::DEFAULT_FOV;
	cameraNear = SceneCamera::DEFAULT_NEAR;
	cameraFar = SceneCamera::DEFAULT_FAR;
	cameraOrtho = false;
	activeCamera().reset();
	frameCameraOnObject();
}

void Application::selectCamera(size_t index) {
	if (index >= cameraCount) return;

	activeCameraIndex = index;
	cameraController.setCamera(activeCamera());
	loadCameraAttributesToGui();
	frameCameraOnObject();
	syncModelCameras();

	ofLog() << "<camera: " << activeCamera().getName() << ">";
}

void Application::onCameraSelectorChanged(int & value) {
	size_t index = static_cast<size_t>(value - 1);
	if (index != activeCameraIndex) selectCamera(index);
}

void Application::loadCameraAttributesToGui() {
	const SceneCamera & camera = activeCamera();
	cameraFov = camera.getFov();
	cameraNear = camera.getNearClip();
	cameraFar = camera.getFarClip();
	cameraOrtho = camera.isOrtho();
	cameraNameLabel = camera.getName();

	int selectorValue = static_cast<int>(activeCameraIndex) + 1;
	if (cameraSelector.get() != selectorValue) cameraSelector = selectorValue;
}

void Application::frameCameraOnObject() {
	auto centerOf = [](const SceneObject3d & model) { return model.getCenter3d(); };

	glm::vec3 sum(0.f);
	int count = 0;
	float largest = 0.f;
	auto accumulate = [&](const unordered_set<SceneObject *> & objects) {
		for (SceneObject * object : objects) {
			auto * model = dynamic_cast<SceneObject3d *>(object);
			if (model) {
				sum += centerOf(*model);
				largest = max(largest, max(model->size.x, model->size.y));
				++count;
			}
		}
	};

	if (scene.isIsolating()) {
		accumulate(scene.getIsolated());
		if (count > 0) {
			activeCamera().frame(sum / static_cast<float>(count), largest);
			return;
		}
	}

	accumulate(transformTool.getSelection());
	if (count == 0) {
		for (const auto & object : scene.getObjects()) {
			auto * model = dynamic_cast<SceneObject3d *>(object.get());
			if (model) {
				sum += centerOf(*model);
				++count;
			}
		}
	}
	if (count == 0) return;

	activeCamera().setTarget(sum / static_cast<float>(count));
}

bool Application::isolateSelection() {
	unordered_set<SceneObject *> models;
	for (SceneObject * object : transformTool.getSelection()) {
		if (dynamic_cast<SceneObject3d *>(object)) models.insert(object);
	}
	if (models.empty()) return false;
	if (models == scene.getIsolated()) return true;

	scene.isolate(models);
	ofLog() << "<isolation: " << models.size() << " modele(s)>";
	return true;
}

void Application::showWholeScene() {
	scene.clearIsolation();
	bool first = true;
	ofRectangle area;
	float nearest = 0.f, farthest = 0.f;
	for (const auto & object : scene.getObjects()) {
		auto * object3d = dynamic_cast<SceneObject3d *>(object.get());
		if (!object3d) continue;
		glm::vec3 c = object3d->getCenter3d();
		ofRectangle bounds = object3d->getBounds();
		if (first) {
			area = bounds;
			nearest = farthest = c.z;
			first = false;
		} else {
			area.growToInclude(bounds);
			nearest = min(nearest, c.z);
			farthest = max(farthest, c.z);
		}
	}

	if (!first) {
		glm::vec3 center(area.getCenter().x, area.getCenter().y, (nearest + farthest) * 0.5f);
		float extent = max({ area.width, area.height, farthest - nearest });
		activeCamera().frame(center, extent);
	}
	ofLog() << "<toute la scene>";
}

void Application::syncModelCameras() {
	for (const auto & object : scene.getObjects()) {
		if (auto * model = dynamic_cast<SceneObject3d *>(object.get())) {
			model->camera = &activeCamera();
		}
	}
}

void Application::drawCameraLabel() const {
	const SceneCamera & camera = activeCamera();
	string text = "camera " + ofToString(activeCameraIndex + 1) + "/" + ofToString(cameraCount)
		+ " : " + camera.getName() + (camera.isOrtho() ? " (orthogonale)" : " (perspective)");
	if (scene.isIsolating()) {
		const auto & isolated = scene.getIsolated();
		text += isolated.size() == 1 ? " | isole : " + (*isolated.begin())->name + " (0 = tout)"
									 : " | isole : " + ofToString(isolated.size()) + " objets (0 = tout)";
	}
	ofDrawBitmapStringHighlight(text, ofGetWidth() - 8 * static_cast<int>(text.size()) - 20, 24,
		ofColor(0, 0, 0, 160), ofColor(255));
}

bool Application::isOverUi(int x, int y) const {
	if (!showGui) return collapsedGuiButton.inside(x, y);
	return x< canvasLeft() || x >= canvasRight();
}

float Application::canvasLeft() const {
	return showGui ? (gui.getWidth() + scrollbarTrackWidth) : 0.0f;
}

float Application::canvasRight() const {
	return showGui ? ofGetWidth() - inspector.getWidth() : ofGetWidth();
}

void Application::exit() {
	guiListeners.unsubscribeAll();

	cursor.exit();

	ofLog() << "<app::exit>";
}

array<ofParameter<float> *, 5> Application::transformParameters() {
	return { &transformX, &transformY, &transformRotation, &transformWidth, &transformHeight };

}

void Application::setupSpriteGui() {
	groupSprites.setup("animation sprites (n)");

	spriteNameLabel.set("animation", spriteLibrary.animations().empty()
		? "aucune" : spriteLibrary.animations()[0].name);
	spriteNameLabelGui.setup(spriteNameLabel);
	groupSprites.add(&spriteNameLabelGui);

	groupSprites.add(spriteFps.set("images par seconde", 12.0f, 1.0f, 30.0f));
	groupSprites.add(spritePlaying.set("lecture", true));
	guiListeners.push(spriteFps.newListener(this, &Application::onSpriteFpsChanged));
	guiListeners.push(spritePlaying.newListener(this, &Application::onSpritePlayingChanged));

	groupSprites.add(spriteGenFrames.set("cases a generer", 12, 4, 24));
	groupSprites.add(spriteGenCellSize.set("taille d'une case (px)", 128, 32, 256));
	generateSpriteButton.setup("generer une feuille (rotation)");
	listenToButton(generateSpriteButton, &Application::onGenerateSpritePressed);
	groupSprites.add(&generateSpriteButton);

	groupSprites.add(spriteImportDetect.set("detecter la grille", true));
	groupSprites.add(spriteImportColumns.set("import : colonnes", 4, 1, SpriteLibrary::maxGridDivisions));
	groupSprites.add(spriteImportRows.set("import : lignes", 1, 1, SpriteLibrary::maxGridDivisions));
	groupSprites.add(spriteImportFrames.set("import : cases (0 = toutes)", 0, 0,
		SpriteLibrary::maxGridDivisions * SpriteLibrary::maxGridDivisions));
	importSpriteFileButton.setup("importer une feuille de sprites");
	listenToButton(importSpriteFileButton, &Application::onImportSpriteFilePressed);
	groupSprites.add(&importSpriteFileButton);

	gui.add(&groupSprites);
}

void Application::selectSpriteAnimation(size_t index) {
	const auto & animations = spriteLibrary.animations();
	if (index >= animations.size()) return;

	currentSpriteIndex = index;
	setToolType(ToolType::Sprite);

	isSyncingSpriteGui = true;
	spriteNameLabel = animations[index].name;
	spriteFps = animations[index].fps;
	spritePlaying = true;
	isSyncingSpriteGui = false;

	ofLog() << "<sprite: " << animations[index].name << ">";
}

unique_ptr<SceneSprite> Application::makeSprite(const glm::vec2 & start, const glm::vec2 & end) const {
	const auto & animations = spriteLibrary.animations();
	if (currentSpriteIndex >= animations.size()) return nullptr;

	const SpriteAnimation & animation = animations[currentSpriteIndex];
	auto sheet = spriteLibrary.sheetFor(animation);
	if (!sheet) return nullptr;

	auto sprite = make_unique<SceneSprite>(sheet, animation);
	sprite->fps = spriteFps;

	glm::vec2 extent = glm::abs(end - start);
	float height = max(extent.y, extent.x / animation.aspectRatio());
	if (glm::length(end - start) < minShapeSize) height = animation.frameHeight * 2.0f;
	sprite->size = { height * animation.aspectRatio(), height };
	sprite->position = (start + end) * 0.5f - sprite->size * 0.5f;
	return sprite;
}

void Application::addSprite() {
	if (auto sprite = makeSprite(mousePressPos, mouseCurrentPos)) {
		history.execute(make_unique<AddObjectCommand>(&scene, move(sprite)));
	}
}

void Application::updateSprites(float deltaSeconds) {
	for (const auto & object : scene.getObjects()) {
		if (auto * sprite = dynamic_cast<SceneSprite *>(object.get())) {
			sprite->advance(deltaSeconds);
		}
	}
}

vector<SceneSprite *> Application::selectedSprites() const {
	vector<SceneSprite *> sprites;
	for (SceneObject * object : transformTool.getSelection()) {
		if (auto * sprite = dynamic_cast<SceneSprite *>(object)) sprites.push_back(sprite);
	}
	return sprites;
}

void Application::syncSpriteGui() {
	auto sprites = selectedSprites();
	const SceneSprite * source = sprites.empty() ? nullptr : sprites.front();
	if (source == spriteGuiSource) return;
	spriteGuiSource = source;
	if (!source) return;

	isSyncingSpriteGui = true;
	spriteNameLabel = source->getAnimation().name;
	spriteFps = source->fps;
	spritePlaying = source->playing;
	isSyncingSpriteGui = false;
}

void Application::onSpriteFpsChanged(float & value) {
	if (isSyncingSpriteGui) return;
	for (SceneSprite * sprite : selectedSprites()) sprite->fps = value;
}

void Application::onSpritePlayingChanged(bool & value) {
	if (isSyncingSpriteGui) return;
	for (SceneSprite * sprite : selectedSprites()) sprite->playing = value;
}

void Application::onGenerateSpritePressed() {
	const auto & selection = transformTool.getSelection();
	if (selection.size() != 1) {
		ofLog() << "<selectionnez un seul objet pour generer une feuille de sprites>";
		return;
	}

	SpriteSheetGenerator::Result result;
	if (!spriteSheetGenerator.generateRotation(**selection.begin(), spriteGenFrames, spriteGenCellSize,
			SpriteLibrary::generatedFolder, result)) {
		return;
	}

	size_t index = spriteLibrary.add(result.animation, result.sheet);
	selectSpriteAnimation(index);
}

void Application::onImportSpriteFilePressed() {
	ofFileDialogResult result = ofSystemLoadDialog("Choisir une feuille de sprites");
	if (!result.bSuccess) return;

	SpriteLibrary::ImportSettings settings;
	settings.columns = spriteImportColumns;
	settings.rows = spriteImportRows;
	settings.frameCount = spriteImportFrames;
	settings.fps = spriteFps;
	settings.detectGrid = spriteImportDetect;

	size_t index = 0;
	string error;
	const bool imported = spriteLibrary.import(ofBufferFromFile(result.getPath(), true),
		ofFilePath::removeExt(result.getName()), settings, index, error);

	if (settings.detected) {
		spriteImportColumns = settings.columns;
		spriteImportRows = settings.rows;
		spriteImportFrames = settings.frameCount;
		ofLog() << "<grille detectee: " << settings.columns << " x " << settings.rows
				<< ", " << settings.frameCount << " cases>";
	} else if (settings.detectGrid) {
		ofLog() << "<grille non detectee, valeurs du panneau utilisees>";
	}

	if (!imported) {
		ofLogError() << "<import de la feuille de sprites : " << error << ">";
		return;
	}
	selectSpriteAnimation(index);
}
