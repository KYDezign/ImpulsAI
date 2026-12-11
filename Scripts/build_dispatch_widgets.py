import unreal as ue

tools = ue.AssetToolsHelpers.get_asset_tools()
for folder, name in [('Atoms','DispatchAction'), ('Panels','DispatchPanel')]:
    directory = '/Game/ImpulsAI/UI/' + folder
    asset = 'WBP_' + name
    path = directory + '/' + asset
    parent = ue.load_class(None, '/Script/ImpulsAI.' + name)
    assert parent, name
    if ue.EditorAssetLibrary.does_asset_exist(path):
        bp = ue.load_asset(path)
    else:
        factory = ue.WidgetBlueprintFactory()
        factory.set_editor_property('parent_class', parent)
        bp = tools.create_asset(asset, directory, ue.WidgetBlueprint, factory)
    assert bp, path
    ue.BlueprintEditorLibrary.compile_blueprint(bp)
    assert ue.EditorAssetLibrary.save_loaded_asset(bp, only_if_is_dirty=False)
    assert ue.EditorAssetLibrary.load_blueprint_class(path)
