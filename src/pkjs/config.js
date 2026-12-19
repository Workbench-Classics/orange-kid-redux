module.exports = [
  { type: 'heading', defaultValue: 'Orange Kid Redux' },
  {
    type: 'section',
    items: [
      { type: 'heading', size: 4, defaultValue: 'Look' },
      {
        type: 'radiogroup',
        messageKey: 'Style',
        label: 'Style',
        defaultValue: '0',
        options: [
          { label: 'Classic: big sliding words', value: '0' },
          { label: 'Dialogue: words that type themselves out', value: '1' }
        ]
      },
      {
        type: 'toggle',
        messageKey: 'Border',
        label: 'Border',
        description: 'A game-style frame around the words and the date.',
        defaultValue: false
      },
      {
        type: 'select',
        messageKey: 'WindowFlavor',
        label: 'Border flavor',
        defaultValue: '0',
        capabilities: ['COLOR'],
        options: [
          { label: 'Plain', value: '0' },
          { label: 'Mint', value: '1' },
          { label: 'Strawberry', value: '2' },
          { label: 'Banana', value: '3' },
          { label: 'Peanut', value: '4' },
          { label: 'Blueberry', value: '5' },
          { label: 'Custom', value: '6' }
        ]
      },
      {
        type: 'color',
        messageKey: 'BorderColor',
        label: 'Custom border: light line',
        defaultValue: 'FFFFFF',
        capabilities: ['COLOR']
      },
      {
        type: 'color',
        messageKey: 'BorderShadeColor',
        label: 'Custom border: shade',
        defaultValue: 'AAAAAA',
        capabilities: ['COLOR']
      }
    ]
  },
  {
    type: 'section',
    items: [
      { type: 'heading', size: 4, defaultValue: 'Wording' },
      {
        type: 'radiogroup',
        messageKey: 'Fuzziness',
        label: 'How fuzzy?',
        defaultValue: '0',
        options: [
          { label: 'Quarter hour: A little after Seven Thirty', value: '0' },
          { label: 'Half hour: Around Seven Thirty', value: '1' },
          { label: 'Hour: Seven-ish', value: '2' },
          { label: 'Part of the day: Evening', value: '3' }
        ]
      },
      {
        type: 'radiogroup',
        messageKey: 'HourWords',
        label: 'Hours',
        defaultValue: '0',
        options: [
          { label: 'Seven o\'Clock', value: '0' },
          { label: 'Nineteen Hundred', value: '1' }
        ]
      },
      {
        type: 'radiogroup',
        messageKey: 'ItIsGrace',
        label: 'When to say "It is"',
        description: 'For the quarter hour wording.',
        defaultValue: '0',
        options: [
          { label: 'Only on the exact minute', value: '0' },
          { label: 'Also 30 seconds either side', value: '1' },
          { label: 'Also a minute either side', value: '2' }
        ]
      },
      {
        type: 'toggle',
        messageKey: 'FlickTime',
        label: 'Flick for the exact time',
        description: 'Flick your wrist to see the time in digits for a few seconds.',
        defaultValue: false
      }
    ]
  },
  {
    type: 'section',
    items: [
      { type: 'heading', size: 4, defaultValue: 'Colors' },
      {
        type: 'color',
        messageKey: 'TextColor',
        label: 'Time',
        defaultValue: 'FFFFFF',
        capabilities: ['COLOR']
      },
      {
        type: 'color',
        messageKey: 'BackgroundColor',
        label: 'Background',
        defaultValue: '000000',
        capabilities: ['COLOR']
      },
      {
        type: 'text',
        id: 'SameColorWarning',
        defaultValue: '<b>The time and background are the same color.</b> The watch will show the time in black or white instead, so you can read it.',
        capabilities: ['COLOR']
      },
      {
        type: 'color',
        messageKey: 'DateColor',
        label: 'Date and battery',
        defaultValue: 'FF5500',
        capabilities: ['COLOR']
      },
      {
        type: 'radiogroup',
        messageKey: 'InvertMode',
        label: 'Swap time and background colors',
        defaultValue: '0',
        options: [
          { label: 'Never', value: '0' },
          { label: 'In the morning', value: '1' },
          { label: 'Always', value: '2' }
        ]
      }
    ]
  },
  {
    type: 'section',
    items: [
      { type: 'heading', size: 4, defaultValue: 'Extras' },
      {
        type: 'radiogroup',
        messageKey: 'DateFormat',
        label: 'Date',
        defaultValue: '1',
        options: [
          { label: 'Wed Dec 16', value: '1' },
          { label: 'Wed 16 Dec', value: '2' },
          { label: 'Off', value: '0' }
        ]
      },
      {
        type: 'radiogroup',
        messageKey: 'BatteryMode',
        label: 'Low battery icon',
        defaultValue: '1',
        options: [
          { label: 'Only when low (20% or less)', value: '1' },
          { label: 'Always (shows how full it is)', value: '2' },
          { label: 'Off', value: '0' }
        ]
      },
      {
        type: 'toggle',
        messageKey: 'BTNotification',
        label: 'Bluetooth alerts',
        description: 'Vibrate when the phone disconnects or reconnects. Stays silent during Quiet Time.',
        defaultValue: true
      },
      {
        type: 'toggle',
        messageKey: 'ShowCredits',
        label: 'Opening credits',
        description: 'Show the original credits each time the watchface opens.',
        defaultValue: false
      }
    ]
  },
  { type: 'submit', defaultValue: 'Save' },
  {
    type: 'text',
    defaultValue: '<b>Made by Workbench Classics.</b> This watchface is free. If you enjoy it, you can support it with a purchase from our shop: <a id="shop" href="https://workbenchclassics.com" target="_blank" style="color:#ff4700">workbenchclassics.com</a>'
  },
  {
    type: 'text',
    defaultValue: 'Based on Pebble-OrangeKid by ihtnc, which was based on ConvOK by ice2097.'
  }
];
