// Runs inside the Clay config page webview. Clay serializes this function
// into the page, so it must be fully self-contained — no requires or
// references to anything outside its own body.
//
// Two visibility layers, mirroring config-desktop.html:
//  - Sub-group headers (Clay `button`s with ids ending in Btn, defined via
//    groupButton() in config.js) collapse/expand the items listed in GROUPS.
//    Everything starts collapsed.
//  - DEPENDENTS hides a feature's extra settings while its toggle is off
//    (e.g. RainColor only shows when ShowRain is on).
// An item is visible only when its group is open AND its controlling toggle
// (if any) is on. Hidden items still submit their values, so neither
// collapsing nor toggling a feature off loses settings.
module.exports = function (minified) {
  var clayConfig = this;

  var GROUPS = {
    appearanceDataColorBtn: { label: 'Colors', keys: [
      'DataBgColor', 'DataBorderColor', 'DataTextColor', 'DataActiveBgColor',
      'DataActiveBorderColor', 'DataActiveTextColor'] },
    appearanceTopBtn: { label: 'Top', keys: [
      'TopComp', 'TopDataPos', 'TopDataSmart'] },
    appearanceLeftBtn: { label: 'Left', keys: [
      'LeftComp', 'LeftDataPos', 'LeftDataSmart'] },
    appearanceRightBtn: { label: 'Right', keys: [
      'RightComp', 'RightDataPos', 'RightDataSmart'] },
    appearanceBottomBtn: { label: 'Bottom', keys: [
      'BottomComp', 'BottomDataPos', 'BottomDataSmart'] },
    appearanceOtherBtn: { label: 'Other', keys: [
      'BackgroundColor', 'CenterColor', 'TextColor', 'ShowTime',
      'TimeFontSize', 'HourTextColor', 'Hour24', 'GapAmount', 'TrackSwap'] },
    hourTrackBtn: { label: 'Track', keys: [
      'HourActiveColor', 'HourInactiveColor', 'TwelveHourDial', 'NoonTop',
      'HourWidth', 'HourTrackType', 'HourTrackWidth'] },
    hourIndicatorBtn: { label: 'Indicator', keys: [
      'HourIndicator', 'HourSmooth', 'HourIndicatorAbove',
      'HourCornerRadius', 'HourTrailLength', 'HourTrailWidth',
      'HourTrailTaper', 'ShowBadge', 'HourBadgePos', 'HourBadgeColor',
      'HourBadgeTextColor'] },
    hourTicksBtn: { label: 'Tick marks', keys: [
      'HourTicks', 'HourTickColor', 'HourMajorTicks', 'HourMinorTicks',
      'HourTickPos', 'HourTickWidth'] },
    minuteTrackBtn: { label: 'Track', keys: [
      'MinuteActiveColor', 'MinuteInactiveColor', 'MinuteWidth',
      'MinuteTrackType', 'MinuteTrackWidth'] },
    minuteIndicatorBtn: { label: 'Indicator', keys: [
      'MinuteIndicator', 'MinuteIndicatorAbove', 'MinuteCornerRadius',
      'MinuteTrailLength', 'MinuteTrailWidth', 'MinuteTrailTaper',
      'MinuteBadge', 'MinuteBadgePos', 'MinuteBadgeColor',
      'MinuteBadgeTextColor'] },
    minuteTicksBtn: { label: 'Tick marks', keys: [
      'MinuteTicks', 'MinuteTickColor', 'MinuteMajorTicks',
      'MinuteMinorTicks', 'MinuteMinuteTicks', 'MinuteTickPos',
      'MinuteTickWidth', 'TopMarker', 'TopMarkerColor'] },
    stepsBtn: { label: 'Steps', keys: [
      'ShowSteps', 'StepColor', 'StepTarget'] },
    scheduleBtn: { label: 'Schedule', keys: [
      'UseSchedule', 'PinColor', 'PinIconColor', 'InvertPins',
      'WakeIcon', 'WakeTime', 'LunchIcon', 'LunchTime',
      'DinnerIcon', 'DinnerTime', 'BedIcon', 'BedTime'] },
    locationBtn: { label: 'Location', keys: [
      'ShowSunArc', 'SunArcWidth', 'SunArcPos', 'UsePhoneLocation',
      'Latitude', 'Longitude'] },
    weatherBtn: { label: 'Weather', keys: [
      'TempUnit', 'ShowRain', 'RainColor'] }
  };

  // feature toggle -> settings hidden while it is off
  var DEPENDENTS = {
    HourTicks: ['HourTickColor', 'HourMajorTicks', 'HourMinorTicks',
      'HourTickPos', 'HourTickWidth'],
    MinuteTicks: ['MinuteTickColor', 'MinuteMajorTicks', 'MinuteMinorTicks',
      'MinuteMinuteTicks', 'MinuteTickPos', 'MinuteTickWidth'],
    ShowSunArc: ['SunArcWidth', 'SunArcPos'],
    ShowBadge: ['HourBadgePos', 'HourBadgeColor', 'HourBadgeTextColor'],
    MinuteBadge: ['MinuteBadgePos', 'MinuteBadgeColor',
      'MinuteBadgeTextColor'],
    TopMarker: ['TopMarkerColor'],
    ShowSteps: ['StepColor', 'StepTarget'],
    UseSchedule: ['PinColor', 'PinIconColor', 'InvertPins',
      'WakeIcon', 'WakeTime', 'LunchIcon', 'LunchTime',
      'DinnerIcon', 'DinnerTime', 'BedIcon', 'BedTime'],
    ShowRain: ['RainColor']
  };
  // inverted: settings hidden while the toggle is ON
  var DEPENDENTS_OFF = {
    UsePhoneLocation: ['Latitude', 'Longitude'],
    TwelveHourDial: ['NoonTop']
  };
  // select-gated: each entry shows its keys only while the select's value
  // is in showWhen — track line width needs a non-solid track type, corner
  // radius applies to the progress bar, and the comet trail to the moving
  // indicator shapes
  var DEPENDENTS_SELECT = {
    // hour-digit extras only when an hour is shown; font size for any digits
    ShowTime: [
      { keys: ['HourTextColor', 'Hour24'], showWhen: [1, 2] },
      { keys: ['TimeFontSize'], showWhen: [1, 2, 3, 4] }
    ],
    // location only for a visible line; smart move only at the edges
    // (panel colors are now shared in the Data color group)
    TopComp: [
      { keys: ['TopDataPos'], showWhen: [0, 1, 2, 3] }
    ],
    TopDataPos: [
      { keys: ['TopDataSmart'], showWhen: [1, 2] }
    ],
    BottomComp: [
      { keys: ['BottomDataPos'], showWhen: [0, 1, 2, 3] }
    ],
    BottomDataPos: [
      { keys: ['BottomDataSmart'], showWhen: [1, 2] }
    ],
    LeftComp: [
      { keys: ['LeftDataPos'], showWhen: [0, 1, 2, 3] }
    ],
    LeftDataPos: [
      { keys: ['LeftDataSmart'], showWhen: [1, 2] }
    ],
    RightComp: [
      { keys: ['RightDataPos'], showWhen: [0, 1, 2, 3] }
    ],
    RightDataPos: [
      { keys: ['RightDataSmart'], showWhen: [1, 2] }
    ],
    HourTrackType: [
      { keys: ['HourTrackWidth'], showWhen: [1, 2, 3] }
    ],
    MinuteTrackType: [
      { keys: ['MinuteTrackWidth'], showWhen: [1, 2, 3] }
    ],
    HourIndicator: [
      { keys: ['HourCornerRadius'], showWhen: [0, 1] },
      { keys: ['HourIndicatorAbove', 'HourTrailLength', 'HourTrailWidth',
               'HourTrailTaper'],
        showWhen: [5, 6, 7, 8] }
    ],
    MinuteIndicator: [
      { keys: ['MinuteCornerRadius'], showWhen: [0, 1] },
      { keys: ['MinuteIndicatorAbove', 'MinuteTrailLength',
               'MinuteTrailWidth', 'MinuteTrailTaper'],
        showWhen: [5, 6, 7, 8] }
    ]
  };

  // One level of nesting: a parent button shows/hides a set of child group
  // buttons (and, transitively, their items). A child's items are visible
  // only when the parent is open AND the child is open.
  var PARENTS = {
    appearanceDataBtn: { label: 'Data info', children: [
      'appearanceDataColorBtn', 'appearanceTopBtn', 'appearanceLeftBtn',
      'appearanceRightBtn', 'appearanceBottomBtn'] }
  };

  var open = {};         // group/parent button id -> expanded?
  var groupOf = {};      // messageKey -> group button id
  var parentOf = {};     // child group button id -> parent button id
  var controllerOf = {}; // messageKey -> {key, invert} toggle that gates it

  Object.keys(GROUPS).forEach(function (id) {
    open[id] = false;
    GROUPS[id].keys.forEach(function (key) { groupOf[key] = id; });
  });
  Object.keys(PARENTS).forEach(function (pid) {
    open[pid] = false;
    PARENTS[pid].children.forEach(function (cid) { parentOf[cid] = pid; });
  });
  Object.keys(DEPENDENTS).forEach(function (ctrl) {
    DEPENDENTS[ctrl].forEach(function (key) {
      controllerOf[key] = { key: ctrl, invert: false };
    });
  });
  Object.keys(DEPENDENTS_OFF).forEach(function (ctrl) {
    DEPENDENTS_OFF[ctrl].forEach(function (key) {
      controllerOf[key] = { key: ctrl, invert: true };
    });
  });
  Object.keys(DEPENDENTS_SELECT).forEach(function (ctrl) {
    DEPENDENTS_SELECT[ctrl].forEach(function (rule) {
      rule.keys.forEach(function (key) {
        controllerOf[key] = { key: ctrl, showWhen: rule.showWhen };
      });
    });
  });

  clayConfig.on(clayConfig.EVENTS.AFTER_BUILD, function () {
    function refresh(keys) {
      keys.forEach(function (key) {
        var item = clayConfig.getItemByMessageKey(key);
        if (!item) { return; }
        var gid = groupOf[key];
        var visible = open[gid] &&
          (parentOf[gid] === undefined || open[parentOf[gid]]);
        var gate = controllerOf[key];
        if (visible && gate) {
          var ctrl = clayConfig.getItemByMessageKey(gate.key);
          if (ctrl) {
            if (gate.showWhen !== undefined) {
              if (gate.showWhen.indexOf(parseInt(ctrl.get(), 10)) < 0) {
                visible = false;
              }
            } else {
              var on = !!ctrl.get();
              if (gate.invert ? on : !on) { visible = false; }
            }
          }
        }
        if (visible) { item.show(); } else { item.hide(); }
      });
    }

    Object.keys(GROUPS).forEach(function (id) {
      var button = clayConfig.getItemById(id);
      if (!button) { return; }
      button.on('click', function () {
        open[id] = !open[id];
        button.set((open[id] ? '▾ ' : '▸ ') + GROUPS[id].label);
        refresh(GROUPS[id].keys);
      });
      refresh(GROUPS[id].keys);
    });

    // Parent buttons toggle their child group buttons (and their items)
    Object.keys(PARENTS).forEach(function (pid) {
      var button = clayConfig.getItemById(pid);
      if (!button) { return; }
      function applyChildren() {
        PARENTS[pid].children.forEach(function (cid) {
          var cbtn = clayConfig.getItemById(cid);
          if (cbtn) { open[pid] ? cbtn.show() : cbtn.hide(); }
          if (GROUPS[cid]) { refresh(GROUPS[cid].keys); }
        });
      }
      button.on('click', function () {
        open[pid] = !open[pid];
        button.set((open[pid] ? '▾ ' : '▸ ') + PARENTS[pid].label);
        applyChildren();
      });
      applyChildren();
    });

    Object.keys(DEPENDENTS).concat(Object.keys(DEPENDENTS_OFF))
      .concat(Object.keys(DEPENDENTS_SELECT))
      .forEach(function (ctrl) {
        var item = clayConfig.getItemByMessageKey(ctrl);
        if (!item) { return; }
        var deps = (DEPENDENTS[ctrl] || []).concat(DEPENDENTS_OFF[ctrl] || []);
        (DEPENDENTS_SELECT[ctrl] || []).forEach(function (rule) {
          deps = deps.concat(rule.keys);
        });
        item.on('change', function () { refresh(deps); });
      });
  });
};
