using UnityEditor;

// Import rules for hand-made creatures in Assets/Resources/Creatures/<id>/.
// CreatureArt reads the meshes at runtime, so they must stay readable. The rig and its clips
// are not used yet (the swim wave runs in LagoonTextured.shader).
public sealed class CreatureImport : AssetPostprocessor {
    const string Folder = "Assets/Resources/Creatures/";

    void OnPreprocessModel() {
        if (!assetPath.StartsWith(Folder)) return;
        var importer = (ModelImporter)assetImporter;
        importer.isReadable = true;
        importer.importAnimation = false;
        importer.importCameras = false;
        importer.importLights = false;
        importer.importBlendShapes = false;
        importer.materialImportMode = ModelImporterMaterialImportMode.ImportViaMaterialDescription;
    }

    void OnPreprocessTexture() {
        if (!assetPath.StartsWith(Folder)) return;
        var importer = (TextureImporter)assetImporter;
        importer.maxTextureSize = 4096;
        if (assetPath.Contains("_Normal")) {
            importer.textureType = TextureImporterType.NormalMap;
            importer.sRGBTexture = false;
        }
    }
}
