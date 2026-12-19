// Runs inside the settings page. Clay copies this function there as text, so it
// cannot use anything from outside itself.
module.exports = function() {
  var page = this;

  function showIf(item, wanted) {
    if (wanted) item.show(); else item.hide();
  }

  page.on(page.EVENTS.AFTER_BUILD, function() {
    var flavor = page.getItemByMessageKey('WindowFlavor');
    if (!flavor) return;  // black and white watches have no color settings
    var light = page.getItemByMessageKey('BorderColor');
    var shade = page.getItemByMessageKey('BorderShadeColor');
    var text = page.getItemByMessageKey('TextColor');
    var background = page.getItemByMessageKey('BackgroundColor');
    var warning = page.getItemById('SameColorWarning');

    function update() {
      var custom = flavor.get() === '6';
      showIf(light, custom);
      showIf(shade, custom);
      showIf(warning, text.get() === background.get());
    }

    flavor.on('change', update);
    text.on('change', update);
    background.on('change', update);
    update();
  });
};
