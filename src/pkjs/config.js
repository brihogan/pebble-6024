// Glyph ids shared with watchface.c prv_draw_glyph and config-desktop.html
var ICON_OPTIONS = [
  { label: 'Alarm clock', value: 0 },
  { label: 'Fork', value: 1 },
  { label: 'Fork & knife', value: 2 },
  { label: 'Moon', value: 3 },
  { label: 'Coffee', value: 4 },
  { label: 'Pill', value: 5 },
  { label: 'Dumbbell', value: 6 },
  { label: 'Water', value: 7 },
  { label: 'Heart', value: 8 },
  { label: 'Sun', value: 9 },
  { label: 'Book', value: 10 },
  { label: 'Work', value: 11 },
  { label: 'Bike', value: 12 },
  { label: 'Music', value: 13 },
  { label: 'Paw', value: 14 }
];

function scheduleSlot(n, iconKey, timeKey, iconDefault, timeDefault) {
  return [
    {
      type: 'select',
      messageKey: iconKey,
      label: 'Icon ' + n,
      defaultValue: iconDefault,
      options: ICON_OPTIONS
    },
    {
      type: 'input',
      messageKey: timeKey,
      label: 'Time ' + n,
      defaultValue: timeDefault,
      attributes: { type: 'time' }
    }
  ];
}

// Sub-group headers: custom-clay.js collapses each button's items on load
// and toggles them on tap. Button ids must match the GROUPS map there.
function groupButton(id, label) {
  return { type: 'button', id: id, defaultValue: '▸ ' + label };
}

module.exports = [
  {
    type: 'heading',
    defaultValue: '6024 Settings'
  },
  {
    type: 'section',
    items: [
      { type: 'heading', defaultValue: 'Appearance' },
      groupButton('appearanceDataBtn', 'Data info'),
      groupButton('appearanceDataColorBtn', 'Colors'),
      {
        type: 'color',
        messageKey: 'DataBgColor',
        label: 'Background (over empty track)',
        description: 'Shared by the top, bottom, left and right data panels.',
        defaultValue: '000000',
        sunlight: false
      },
      {
        type: 'color',
        messageKey: 'DataBorderColor',
        label: 'Outline (over empty track)',
        defaultValue: 'FFFFFF',
        sunlight: false
      },
      {
        type: 'color',
        messageKey: 'DataTextColor',
        label: 'Text (over empty track)',
        defaultValue: 'FFFFFF',
        sunlight: false
      },
      {
        type: 'color',
        messageKey: 'DataActiveBgColor',
        label: 'Background (over progress)',
        defaultValue: '000000',
        sunlight: false
      },
      {
        type: 'color',
        messageKey: 'DataActiveBorderColor',
        label: 'Outline (over progress)',
        defaultValue: 'FFFFFF',
        sunlight: false
      },
      {
        type: 'color',
        messageKey: 'DataActiveTextColor',
        label: 'Text (over progress)',
        defaultValue: 'FFFFFF',
        sunlight: false
      },
      groupButton('appearanceTopBtn', 'Top'),
      {
        type: 'select',
        messageKey: 'TopComp',
        label: 'Top data',
        defaultValue: 0,
        options: [
          { label: 'Weather', value: 0 },
          { label: 'Day & date', value: 1 },
          { label: 'Month & year', value: 2 },
          { label: 'Steps today', value: 3 },
          { label: 'Hidden', value: 4 }
        ]
      },
      {
        type: 'select',
        messageKey: 'TopDataPos',
        label: 'Top data location',
        description: 'The edge positions arch the data along the dial edge in its own outlined panel.',
        defaultValue: 0,
        options: [
          { label: 'Above time', value: 0 },
          { label: 'Top-left edge', value: 1 },
          { label: 'Top edge', value: 2 }
        ]
      },
      {
        type: 'toggle',
        messageKey: 'TopDataSmart',
        label: 'Smart move',
        description: 'The panel slides off the progress edge so it always sits fully inside or fully outside the fill.',
        defaultValue: true
      },
      groupButton('appearanceLeftBtn', 'Left'),
      {
        type: 'select',
        messageKey: 'LeftComp',
        label: 'Left data',
        defaultValue: 4,
        options: [
          { label: 'Weather', value: 0 },
          { label: 'Day & date', value: 1 },
          { label: 'Month & year', value: 2 },
          { label: 'Steps today', value: 3 },
          { label: 'Hidden', value: 4 }
        ]
      },
      {
        type: 'select',
        messageKey: 'LeftDataPos',
        label: 'Left data location',
        defaultValue: 0,
        options: [
          { label: 'Off', value: 0 },
          { label: 'Left edge', value: 1 },
          { label: 'Bottom-left edge', value: 2 }
        ]
      },
      {
        type: 'toggle',
        messageKey: 'LeftDataSmart',
        label: 'Smart move',
        description: 'The panel slides off the progress edge so it always sits fully inside or fully outside the fill.',
        defaultValue: true
      },
      groupButton('appearanceRightBtn', 'Right'),
      {
        type: 'select',
        messageKey: 'RightComp',
        label: 'Right data',
        defaultValue: 4,
        options: [
          { label: 'Weather', value: 0 },
          { label: 'Day & date', value: 1 },
          { label: 'Month & year', value: 2 },
          { label: 'Steps today', value: 3 },
          { label: 'Hidden', value: 4 }
        ]
      },
      {
        type: 'select',
        messageKey: 'RightDataPos',
        label: 'Right data location',
        defaultValue: 0,
        options: [
          { label: 'Off', value: 0 },
          { label: 'Top-right edge', value: 1 },
          { label: 'Right edge', value: 2 }
        ]
      },
      {
        type: 'toggle',
        messageKey: 'RightDataSmart',
        label: 'Smart move',
        description: 'The panel slides off the progress edge so it always sits fully inside or fully outside the fill.',
        defaultValue: true
      },
      groupButton('appearanceBottomBtn', 'Bottom'),
      {
        type: 'select',
        messageKey: 'BottomComp',
        label: 'Bottom data',
        defaultValue: 1,
        options: [
          { label: 'Weather', value: 0 },
          { label: 'Day & date', value: 1 },
          { label: 'Month & year', value: 2 },
          { label: 'Steps today', value: 3 },
          { label: 'Hidden', value: 4 }
        ]
      },
      {
        type: 'select',
        messageKey: 'BottomDataPos',
        label: 'Bottom data location',
        defaultValue: 0,
        options: [
          { label: 'Below time', value: 0 },
          { label: 'Bottom-right edge', value: 1 },
          { label: 'Bottom edge', value: 2 }
        ]
      },
      {
        type: 'toggle',
        messageKey: 'BottomDataSmart',
        label: 'Smart move',
        description: 'The panel slides off the minute progress edge so it always sits fully inside or fully outside the fill.',
        defaultValue: true
      },
      groupButton('appearanceOtherBtn', 'Other'),
      {
        type: 'color',
        messageKey: 'BackgroundColor',
        label: 'Background color',
        defaultValue: '000000',
        sunlight: false
      },
      {
        type: 'color',
        messageKey: 'CenterColor',
        label: 'Center color',
        defaultValue: '000000',
        sunlight: false
      },
      {
        type: 'color',
        messageKey: 'TextColor',
        label: 'Text color',
        description: 'Month, minutes, and date text.',
        defaultValue: 'FFFFFF',
        sunlight: false
      },
      {
        type: 'select',
        messageKey: 'ShowTime',
        label: 'Time digits',
        description: 'Hidden tucks the top and bottom lines toward the center.',
        defaultValue: 1,
        options: [
          { label: 'Full', value: 1 },
          { label: 'Hour only', value: 2 },
          { label: 'Minutes only', value: 3 },
          { label: 'Seconds only', value: 4 },
          { label: 'Hidden', value: 0 }
        ]
      },
      {
        type: 'select',
        messageKey: 'TimeFontSize',
        label: 'Time font size',
        defaultValue: 2,
        options: [
          { label: 'X-Small', value: 0 },
          { label: 'Small', value: 1 },
          { label: 'Normal', value: 2 },
          { label: 'Large', value: 3 },
          { label: 'X-Large', value: 4 }
        ]
      },
      {
        type: 'color',
        messageKey: 'HourTextColor',
        label: 'Hour text color',
        description: 'The big hour digit.',
        defaultValue: 'FF5500',
        sunlight: false
      },
      {
        type: 'toggle',
        messageKey: 'Hour24',
        label: '24-hour hour digit',
        defaultValue: false
      },
      {
        type: 'slider',
        messageKey: 'GapAmount',
        label: 'Gap amount',
        description: 'Pixels between the minute track, hour track, sun arc, and center disc.',
        defaultValue: 2,
        min: 0,
        max: 5
      },
      {
        type: 'toggle',
        messageKey: 'TrackSwap',
        label: 'Swap hour/minute position',
        description: 'Puts the hour track on the outer rim and the minute track inside it.',
        defaultValue: false
      }
    ]
  },
  {
    type: 'section',
    items: [
      { type: 'heading', defaultValue: 'Hours' },
      groupButton('hourTrackBtn', 'Track'),
      {
        type: 'color',
        messageKey: 'HourActiveColor',
        label: 'Active (fill)',
        defaultValue: 'FF5500',
        sunlight: false
      },
      {
        type: 'color',
        messageKey: 'HourInactiveColor',
        label: 'Inactive (track)',
        defaultValue: '550000',
        sunlight: false
      },
      {
        type: 'toggle',
        messageKey: 'TwelveHourDial',
        label: 'Use 12 hour mode',
        description: 'The hour band spans 12 hours; far-away schedule pins hide, and rain/steps/sun arc clip to the half-day window.',
        defaultValue: false
      },
      {
        type: 'toggle',
        messageKey: 'NoonTop',
        label: 'Noon at top',
        description: 'Off puts midnight at the top; the day progress starts there instead of the bottom.',
        defaultValue: true
      },
      {
        type: 'slider',
        messageKey: 'HourWidth',
        label: 'Width',
        defaultValue: 21,
        min: 5,
        max: 40
      },
      {
        type: 'select',
        messageKey: 'HourTrackType',
        label: 'Track type',
        defaultValue: 0,
        options: [
          { label: 'Solid', value: 0 },
          { label: 'Center line', value: 1 },
          { label: 'Inner line', value: 2 },
          { label: 'Outer line', value: 3 },
          { label: 'Hidden', value: 4 }
        ]
      },
      {
        type: 'slider',
        messageKey: 'HourTrackWidth',
        label: 'Track width',
        defaultValue: 3,
        min: 1,
        max: 10
      },
      groupButton('hourIndicatorBtn', 'Indicator'),
      {
        type: 'select',
        messageKey: 'HourIndicator',
        label: 'Indicator',
        defaultValue: 0,
        options: [
          { label: 'Progress bar', value: 0 },
          { label: 'Progress bar inverted', value: 1 },
          { label: 'Retro bar', value: 2 },
          { label: 'Retro bar inverted', value: 3 },
          { label: 'Block', value: 4 },
          { label: 'Hand', value: 5 },
          { label: 'Diamond', value: 6 },
          { label: 'Circle', value: 7 },
          { label: 'Triangle', value: 8 }
        ]
      },
      {
        type: 'toggle',
        messageKey: 'HourSmooth',
        label: 'Smooth fill',
        description: 'Fill creeps forward with the minutes; off snaps to the hour tick.',
        defaultValue: true
      },
      {
        type: 'toggle',
        messageKey: 'HourIndicatorAbove',
        label: 'Indicator above ticks',
        description: 'Off draws the indicator and its trail under the tick marks.',
        defaultValue: true
      },
      {
        type: 'slider',
        messageKey: 'HourCornerRadius',
        label: 'Corner radius',
        defaultValue: 0,
        min: 0,
        max: 15
      },
      {
        type: 'slider',
        messageKey: 'HourTrailLength',
        label: 'Trail length',
        description: 'Comet trail behind the indicator, in pixels of arc.',
        defaultValue: 0,
        min: 0,
        max: 400
      },
      {
        type: 'slider',
        messageKey: 'HourTrailWidth',
        label: 'Trail width',
        defaultValue: 8,
        min: 1,
        max: 30
      },
      {
        type: 'toggle',
        messageKey: 'HourTrailTaper',
        label: 'Trail taper',
        description: 'Taper from full width down to a point at the tail.',
        defaultValue: true
      },
      {
        type: 'toggle',
        messageKey: 'ShowBadge',
        label: 'Hour badge on the dial',
        description: 'With the circle indicator, controls the numeral inside it instead.',
        defaultValue: true
      },
      {
        type: 'select',
        messageKey: 'HourBadgePos',
        label: 'Badge position',
        description: 'Locked stays on the hour tick; centered follows the fill edge; inside/outside tuck against it.',
        defaultValue: 0,
        options: [
          { label: 'Centered', value: 1 },
          { label: 'Locked', value: 0 },
          { label: 'Inside edge', value: 2 },
          { label: 'Outside edge', value: 3 }
        ]
      },
      {
        type: 'color',
        messageKey: 'HourBadgeColor',
        label: 'Badge color',
        defaultValue: 'FFFFFF',
        sunlight: false
      },
      {
        type: 'color',
        messageKey: 'HourBadgeTextColor',
        label: 'Badge text color',
        defaultValue: '000000',
        sunlight: false
      },
      groupButton('hourTicksBtn', 'Tick marks'),
      {
        type: 'toggle',
        messageKey: 'HourTicks',
        label: 'Tick marks',
        defaultValue: true
      },
      {
        type: 'color',
        messageKey: 'HourTickColor',
        label: 'Tick marks color',
        defaultValue: 'AA5500',
        sunlight: false
      },
      {
        type: 'toggle',
        messageKey: 'HourMajorTicks',
        label: 'Major ticks',
        description: 'Even hours, spanning the band.',
        defaultValue: true
      },
      {
        type: 'toggle',
        messageKey: 'HourMinorTicks',
        label: 'Minor ticks',
        description: 'Odd hours.',
        defaultValue: true
      },
      {
        type: 'select',
        messageKey: 'HourTickPos',
        label: 'Tick mark position',
        defaultValue: 0,
        options: [
          { label: 'Inner', value: 0 },
          { label: 'Outer', value: 1 },
          { label: 'Center', value: 2 }
        ]
      },
      {
        type: 'slider',
        messageKey: 'HourTickWidth',
        label: 'Tick width',
        defaultValue: 3,
        min: 1,
        max: 5
      }
    ]
  },
  {
    type: 'section',
    items: [
      { type: 'heading', defaultValue: 'Minutes' },
      groupButton('minuteTrackBtn', 'Track'),
      {
        type: 'color',
        messageKey: 'MinuteActiveColor',
        label: 'Active (fill)',
        defaultValue: 'FFFFFF',
        sunlight: false
      },
      {
        type: 'color',
        messageKey: 'MinuteInactiveColor',
        label: 'Inactive (track)',
        defaultValue: '555555',
        sunlight: false
      },
      {
        type: 'slider',
        messageKey: 'MinuteWidth',
        label: 'Width',
        defaultValue: 14,
        min: 5,
        max: 40
      },
      {
        type: 'select',
        messageKey: 'MinuteTrackType',
        label: 'Track type',
        defaultValue: 0,
        options: [
          { label: 'Solid', value: 0 },
          { label: 'Center line', value: 1 },
          { label: 'Inner line', value: 2 },
          { label: 'Outer line', value: 3 },
          { label: 'Hidden', value: 4 }
        ]
      },
      {
        type: 'slider',
        messageKey: 'MinuteTrackWidth',
        label: 'Track width',
        defaultValue: 3,
        min: 1,
        max: 10
      },
      groupButton('minuteIndicatorBtn', 'Indicator'),
      {
        type: 'select',
        messageKey: 'MinuteIndicator',
        label: 'Indicator',
        defaultValue: 0,
        options: [
          { label: 'Progress bar', value: 0 },
          { label: 'Progress bar inverted', value: 1 },
          { label: 'Retro bar', value: 2 },
          { label: 'Retro bar inverted', value: 3 },
          { label: 'Block', value: 4 },
          { label: 'Hand', value: 5 },
          { label: 'Diamond', value: 6 },
          { label: 'Circle', value: 7 },
          { label: 'Triangle', value: 8 }
        ]
      },
      {
        type: 'toggle',
        messageKey: 'MinuteIndicatorAbove',
        label: 'Indicator above ticks',
        description: 'Off draws the indicator and its trail under the tick marks.',
        defaultValue: true
      },
      {
        type: 'slider',
        messageKey: 'MinuteCornerRadius',
        label: 'Corner radius',
        defaultValue: 0,
        min: 0,
        max: 15
      },
      {
        type: 'slider',
        messageKey: 'MinuteTrailLength',
        label: 'Trail length',
        description: 'Comet trail behind the indicator, in pixels of arc.',
        defaultValue: 0,
        min: 0,
        max: 400
      },
      {
        type: 'slider',
        messageKey: 'MinuteTrailWidth',
        label: 'Trail width',
        defaultValue: 8,
        min: 1,
        max: 30
      },
      {
        type: 'toggle',
        messageKey: 'MinuteTrailTaper',
        label: 'Trail taper',
        description: 'Taper from full width down to a point at the tail.',
        defaultValue: true
      },
      {
        type: 'toggle',
        messageKey: 'MinuteBadge',
        label: 'Minute badge on the dial',
        description: 'With the circle indicator, controls the numeral inside it instead.',
        defaultValue: false
      },
      {
        type: 'select',
        messageKey: 'MinuteBadgePos',
        label: 'Badge position',
        defaultValue: 0,
        options: [
          { label: 'Centered', value: 1 },
          { label: 'Locked', value: 0 },
          { label: 'Inside edge', value: 2 },
          { label: 'Outside edge', value: 3 }
        ]
      },
      {
        type: 'color',
        messageKey: 'MinuteBadgeColor',
        label: 'Badge color',
        defaultValue: 'FF5500',
        sunlight: false
      },
      {
        type: 'color',
        messageKey: 'MinuteBadgeTextColor',
        label: 'Badge text color',
        defaultValue: '000000',
        sunlight: false
      },
      groupButton('minuteTicksBtn', 'Tick marks'),
      {
        type: 'toggle',
        messageKey: 'MinuteTicks',
        label: 'Tick marks',
        defaultValue: true
      },
      {
        type: 'color',
        messageKey: 'MinuteTickColor',
        label: 'Tick marks color',
        defaultValue: 'AAAAAA',
        sunlight: false
      },
      {
        type: 'toggle',
        messageKey: 'MinuteMajorTicks',
        label: 'Major ticks',
        description: 'The quarters: 12, 3, 6, and 9.',
        defaultValue: true
      },
      {
        type: 'toggle',
        messageKey: 'MinuteMinorTicks',
        label: 'Minor ticks',
        description: 'The other 5-minute marks.',
        defaultValue: true
      },
      {
        type: 'toggle',
        messageKey: 'MinuteMinuteTicks',
        label: 'Minute ticks',
        description: 'The small tick at every minute between.',
        defaultValue: true
      },
      {
        type: 'select',
        messageKey: 'MinuteTickPos',
        label: 'Tick mark position',
        defaultValue: 0,
        options: [
          { label: 'Outer', value: 0 },
          { label: 'Inner', value: 1 },
          { label: 'Center', value: 2 }
        ]
      },
      {
        type: 'slider',
        messageKey: 'MinuteTickWidth',
        label: 'Tick width',
        defaultValue: 3,
        min: 1,
        max: 5
      },
      {
        type: 'toggle',
        messageKey: 'TopMarker',
        label: 'Top marker (00 triangle)',
        description: 'Inverted triangle at the top of the minute track, for orientation.',
        defaultValue: false
      },
      {
        type: 'color',
        messageKey: 'TopMarkerColor',
        label: 'Top marker color',
        defaultValue: 'AAAAAA',
        sunlight: false
      }
    ]
  },
  {
    type: 'section',
    items: [
      { type: 'heading', defaultValue: 'Complications' },
      groupButton('stepsBtn', 'Steps'),
      {
        type: 'toggle',
        messageKey: 'ShowSteps',
        label: 'Steps (prior 12 hours)',
        defaultValue: true
      },
      {
        type: 'color',
        messageKey: 'StepColor',
        label: 'Step bar color',
        defaultValue: 'FF0000',
        sunlight: false
      },
      {
        type: 'slider',
        messageKey: 'StepTarget',
        label: 'Daily step target',
        description: 'Scales the step bars: a full bar is the target spread over an 18-hour day.',
        defaultValue: 10000,
        min: 1000,
        max: 30000,
        step: 500
      },
      groupButton('scheduleBtn', 'Schedule')
    ]
    .concat([
      {
        type: 'toggle',
        messageKey: 'UseSchedule',
        label: 'Use schedule markings',
        defaultValue: true
      },
      {
        type: 'color',
        messageKey: 'PinColor',
        label: 'Pin color',
        defaultValue: '555555',
        sunlight: false
      },
      {
        type: 'color',
        messageKey: 'PinIconColor',
        label: 'Pin icon color',
        defaultValue: 'FFFFFF',
        sunlight: false
      },
      {
        type: 'toggle',
        messageKey: 'InvertPins',
        label: 'Pins inside the hour track',
        description: 'The bubble sits on the hour track with the pointer aiming inward.',
        defaultValue: false
      }
    ])
    .concat(scheduleSlot(1, 'WakeIcon', 'WakeTime', 0, '07:00'))
    .concat(scheduleSlot(2, 'LunchIcon', 'LunchTime', 1, '12:00'))
    .concat(scheduleSlot(3, 'DinnerIcon', 'DinnerTime', 2, '18:00'))
    .concat(scheduleSlot(4, 'BedIcon', 'BedTime', 3, '22:00'))
    .concat([
      groupButton('locationBtn', 'Location'),
      {
        type: 'toggle',
        messageKey: 'ShowSunArc',
        label: 'Sun arc (day/night ring)',
        defaultValue: true
      },
      {
        type: 'slider',
        messageKey: 'SunArcWidth',
        label: 'Thickness',
        defaultValue: 6,
        min: 3,
        max: 10
      },
      {
        type: 'select',
        messageKey: 'SunArcPos',
        label: 'Position',
        description: 'Where the arc rings the dial relative to the two tracks.',
        defaultValue: 0,
        options: [
          { label: 'Inside both tracks', value: 0 },
          { label: 'Between the tracks', value: 1 },
          { label: 'Outside both tracks', value: 2 }
        ]
      },
      {
        type: 'toggle',
        messageKey: 'UsePhoneLocation',
        label: 'Use phone location',
        description: 'Phone GPS (IP-based in the emulator); turn off to set coordinates manually.',
        defaultValue: true
      },
      {
        type: 'input',
        messageKey: 'Latitude',
        label: 'Latitude',
        defaultValue: '28.5384',
        description: 'Decimal degrees, north positive.'
      },
      {
        type: 'input',
        messageKey: 'Longitude',
        label: 'Longitude',
        defaultValue: '-81.3789',
        description: 'Decimal degrees, east positive (US is negative).'
      },
      groupButton('weatherBtn', 'Weather'),
      {
        type: 'toggle',
        messageKey: 'TempUnit',
        label: 'Fahrenheit',
        description: 'Off shows Celsius.',
        defaultValue: true
      },
      {
        type: 'toggle',
        messageKey: 'ShowRain',
        label: 'Rain forecast (next 12 hours)',
        defaultValue: true
      },
      {
        type: 'color',
        messageKey: 'RainColor',
        label: 'Rain color',
        defaultValue: '55AAFF',
        sunlight: false
      }
    ])
  },
  {
    type: 'submit',
    defaultValue: 'Save'
  }
];
