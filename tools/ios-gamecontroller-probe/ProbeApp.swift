// SPDX-License-Identifier: MIT
// Copyright (c) 2026 otitbridge
import SwiftUI
import GameController
import UIKit

@MainActor
final class Probe: ObservableObject {
    @Published var count = 0
    @Published var report = ""
    private var started = ProcessInfo.processInfo.systemUptime
    private var events: [[String: Any]] = []
    private var previous: Data?
    private var timer: Timer?

    init() {
        sample()
        timer = Timer.scheduledTimer(withTimeInterval: 0.2, repeats: true) { [weak self] _ in
            Task { @MainActor in self?.sample() }
        }
    }

    func reset() {
        events = []; previous = nil; started = ProcessInfo.processInfo.systemUptime; sample()
    }

    func sample() {
        let controllers = GCController.controllers().map { controller -> [String: Any] in
            let profile = controller.physicalInputProfile
            let buttons = profile.buttons.mapValues { ["value": $0.value, "pressed": $0.isPressed] as [String: Any] }
            return ["name": controller.vendorName ?? "", "category": controller.productCategory,
                    "profile_class": String(describing: type(of: profile)),
                    "standard_profile": controller.gamepad != nil,
                    "micro_profile": controller.microGamepad != nil,
                    "extended_profile": controller.extendedGamepad != nil,
                    "buttons": buttons, "axes": profile.axes.mapValues { $0.value },
                    "dpads": profile.dpads.mapValues { ["x": $0.xAxis.value, "y": $0.yAxis.value] }]
        }
        count = controllers.count
        let state: [String: Any] = ["count": count, "controllers": controllers,
            "foreground": UIApplication.shared.applicationState == .active]
        guard let signature = try? JSONSerialization.data(withJSONObject: state, options: [.sortedKeys]) else { return }
        if signature != previous {
            var event = state
            event["seconds"] = ProcessInfo.processInfo.systemUptime - started
            events.append(event)
            if events.count > 100 { events.removeFirst() }
            previous = signature
        }
        let output: [String: Any] = ["probe_version": 1, "os_version": UIDevice.current.systemVersion,
            "elapsed_seconds": ProcessInfo.processInfo.systemUptime - started, "current": state,
            "events": events, "method": "GCController polling, 0.2 seconds, foreground only",
            "scope": "A zero count does not establish failure of USB enumeration. No HID writes or network traffic."]
        if let data = try? JSONSerialization.data(withJSONObject: output, options: [.prettyPrinted, .sortedKeys]),
           let text = String(data: data, encoding: .utf8) { report = text }
    }
}

@main
struct ProbeApp: App {
    @StateObject private var probe = Probe()
    var body: some Scene {
        WindowGroup {
            VStack(alignment: .leading, spacing: 12) {
                Text("GameController 診断").font(.title)
                Text("検出：\(probe.count) 台").font(.title2)
                Text("この画面を前面にしたまま、基板を通常接続してください。0台でもUSB接続自体の失敗とは断定できません。")
                HStack {
                    Button("記録をリセット") { probe.reset() }
                    Button("結果をコピー") { UIPasteboard.general.string = probe.report }
                }.buttonStyle(.bordered)
                ScrollView {
                    Text(probe.report).font(.system(.caption, design: .monospaced))
                        .textSelection(.enabled).frame(maxWidth: .infinity, alignment: .leading)
                }
                Text("記録はアプリ内のメモリだけに保持します。通信・ファーム書き換えは行いません。")
                    .font(.footnote)
            }.padding()
        }
    }
}
