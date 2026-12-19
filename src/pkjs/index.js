var Clay = require('@rebble/clay');
var clayConfig = require('./config');
var settingsPage = require('./settings_page');

new Clay(clayConfig, settingsPage);
