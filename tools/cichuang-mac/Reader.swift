import AppKit
import WebKit
import CoreBluetooth
import CryptoKit
import UniformTypeIdentifiers

// Keep the dictionary alive in the menu bar when its last window is closed.
final class Reader: NSObject, NSApplicationDelegate, WKUIDelegate, WKNavigationDelegate,
                    WKScriptMessageHandler, CBCentralManagerDelegate, CBPeripheralDelegate {
    let service = CBUUID(string: "28a03c01-4c66-4e22-9a18-4a16c1ee1010")
    let channel = CBUUID(string: "28a03c02-4c66-4e22-9a18-4a16c1ee1010")
    var window: NSWindow!
    var web: WKWebView!
    var statusItem: NSStatusItem!
    var central: CBCentralManager?
    var reader: CBPeripheral?
    var characteristic: CBCharacteristic?
    var expected: String?
    var timer: Timer?
    var automatic: Timer?
    var retries = 0
    var lastURL: URL!
    let dictionaryDigest = "7104db7be1ea28074404b841294840cac4dd0cfa5c7a0dc9a6c77d2473900f30"

    // Only the matching offline HTML receives the Bluetooth and save-panel bridge.
    func verified(_ url: URL) -> Data? {
        guard url.isFileURL,
              let size = try? url.resourceValues(forKeys: [.fileSizeKey]).fileSize,
              size < 80_000_000,
              let data = try? Data(contentsOf: url) else { return nil }
        let hash = SHA256.hash(data: data).map { String(format: "%02x", $0) }.joined()
        return hash == dictionaryDigest ? data : nil
    }
    func installDictionary() throws -> URL? {
        let manager = FileManager.default
        let dir = try manager.url(for: .applicationSupportDirectory, in: .userDomainMask, appropriateFor: nil, create: true)
            .appendingPathComponent("Cichuang", isDirectory: true)
        try manager.createDirectory(at: dir, withIntermediateDirectories: true)
        let dest = dir.appendingPathComponent("Dictionary.html")
        if verified(dest) != nil { return dest }
        let folder = Bundle.main.bundleURL.deletingLastPathComponent()
        let choices = [
            Bundle.main.url(forResource: "Dictionary", withExtension: "html"),
            folder.appendingPathComponent("Mandarin-Dictionary-WiFi.html"),
            folder.appendingPathComponent("Dictionary.html")
        ]
        for url in choices.compactMap({ $0 }) {
            if let data = verified(url) {
                try data.write(to: dest, options: .atomic)
                return dest
            }
        }
        let panel = NSOpenPanel()
        panel.message = "Select Mandarin-Dictionary-WiFi.html once. A copy will be saved locally on this Mac."
        panel.prompt = "Use Dictionary"
        panel.allowedContentTypes = [.html]
        panel.allowsMultipleSelection = false
        while panel.runModal() == .OK {
            if let url = panel.url, let data = verified(url) {
                try data.write(to: dest, options: .atomic)
                return dest
            }
            let warning = NSAlert()
            warning.messageText = "Choose the dictionary that came with this version of 词窗."
            warning.informativeText = "This file is different or incomplete. Your previous data is unchanged."
            warning.runModal()
        }
        return nil
    }

    func applicationDidFinishLaunching(_ notification: Notification) {
        let main = NSMenu()
        let app = NSMenu()
        app.addItem(withTitle: "Show Dictionary", action: #selector(showDictionary), keyEquivalent: "0").target = self
        app.addItem(withTitle: "Hide", action: #selector(NSApplication.hide(_:)), keyEquivalent: "h")
        app.addItem(withTitle: "Quit Dictionary", action: #selector(NSApplication.terminate(_:)), keyEquivalent: "q")
        let first = NSMenuItem()
        first.submenu = app
        main.addItem(first)
        let edit = NSMenu(title: "Edit")
        for (n,s,k) in [("Undo","undo:","z"),("Cut","cut:","x"),("Copy","copy:","c"),("Paste","paste:","v"),("Select All","selectAll:","a")] {
            edit.addItem(withTitle: n, action: NSSelectorFromString(s), keyEquivalent: k)
        }
        let second = NSMenuItem()
        second.submenu = edit
        main.addItem(second)
        let win = NSMenu(title: "Window")
        win.addItem(withTitle: "Close Window", action: #selector(NSWindow.performClose(_:)), keyEquivalent: "w")
        let third = NSMenuItem()
        third.submenu = win
        main.addItem(third)
        NSApp.mainMenu = main
        statusItem = NSStatusBar.system.statusItem(withLength: NSStatusItem.variableLength)
        statusItem.button?.title = "词"
        let menu = NSMenu()
        menu.addItem(withTitle: "Open 词窗", action: #selector(showDictionary), keyEquivalent: "").target = self
        menu.addItem(withTitle: "Quit", action: #selector(NSApplication.terminate(_:)), keyEquivalent: "")
        statusItem.menu = menu
        let config = WKWebViewConfiguration()
        config.userContentController.add(self, name: "crosspoint")
        web = WKWebView(frame: .zero, configuration: config)
        web.uiDelegate = self
        web.navigationDelegate = self
        window = NSWindow(contentRect: NSRect(x: 0, y: 0, width: 1130, height: 790),
                          styleMask: [.titled,.closable,.miniaturizable,.resizable], backing: .buffered, defer: false)
        window.contentMinSize = NSSize(width: 785, height: 540)
        window.isReleasedWhenClosed = false
        window.title = "词窗  ·  Mandarin Dictionary"
        window.contentView = web
        window.center()
        window.setFrameAutosaveName("CichuangMain")
        NSApp.activate(ignoringOtherApps: true)
        do {
            guard let file = try installDictionary() else { NSApp.terminate(nil); return }
            lastURL = file
        } catch {
            NSAlert(error: error).runModal()
            NSApp.terminate(nil)
            return
        }
        web.loadFileURL(lastURL, allowingReadAccessTo: lastURL)
        automatic = Timer.scheduledTimer(withTimeInterval: 8, repeats: true) { [weak self] _ in
            self?.web.evaluateJavaScript("void window.crosspointAutoSync?.()", completionHandler: nil)
        }
        showDictionary()
    }
    @objc func showDictionary() {
        NSApp.activate(ignoringOtherApps: true)
        window.makeKeyAndOrderFront(nil)
    }
    func applicationShouldHandleReopen(_ sender: NSApplication, hasVisibleWindows: Bool) -> Bool {
        showDictionary()
        return true
    }
    func applicationShouldTerminateAfterLastWindowClosed(_ sender: NSApplication) -> Bool { false }
    func applicationWillTerminate(_ notification: Notification) { automatic?.invalidate(); finish() }
    func webView(_ webView: WKWebView, decidePolicyFor action: WKNavigationAction, decisionHandler: @escaping (WKNavigationActionPolicy) -> Void) {
        let url = action.request.url
        decisionHandler(url?.isFileURL == true && url?.path == lastURL.path ? .allow : .cancel)
    }
    func webView(_ webView: WKWebView, runOpenPanelWith parameters: WKOpenPanelParameters, initiatedByFrame frame: WKFrameInfo, completionHandler: @escaping ([URL]?) -> Void) {
        let panel = NSOpenPanel()
        panel.allowsMultipleSelection = parameters.allowsMultipleSelection
        panel.canChooseDirectories = false
        panel.beginSheetModal(for: window) { result in completionHandler(result == .OK ? panel.urls : nil) }
    }
    func webView(_ webView: WKWebView, runJavaScriptConfirmPanelWithMessage message: String, initiatedByFrame frame: WKFrameInfo, completionHandler: @escaping (Bool) -> Void) {
        let alert = NSAlert()
        alert.messageText = message
        alert.addButton(withTitle: "Continue")
        alert.addButton(withTitle: "Cancel")
        completionHandler(alert.runModal() == .alertFirstButtonReturn)
    }
    func webView(_ webView: WKWebView, runJavaScriptTextInputPanelWithPrompt prompt: String, defaultText: String?, initiatedByFrame frame: WKFrameInfo, completionHandler: @escaping (String?) -> Void) {
        let alert = NSAlert()
        let text = NSTextField(frame: NSRect(x: 0,y: 0,width: 320,height: 24))
        text.stringValue = defaultText ?? ""
        alert.messageText = prompt
        alert.accessoryView = text
        alert.addButton(withTitle: "OK")
        alert.addButton(withTitle: "Cancel")
        completionHandler(alert.runModal() == .alertFirstButtonReturn ? text.stringValue : nil)
    }
    func send(_ kind: String, _ value: String) {
        guard let data = try? JSONSerialization.data(withJSONObject: [kind,value]),
              let args = String(data: data, encoding: .utf8) else { return }
        web.evaluateJavaScript("void window.crosspointNative(..."+args+")",completionHandler:nil)
    }
    func userContentController(_ userContentController: WKUserContentController, didReceive message: WKScriptMessage) {
        guard message.frameInfo.isMainFrame, message.frameInfo.request.url?.path == lastURL.path,
              let data = message.body as? [String:Any], let cmd = data["action"] as? String else {return}
        switch cmd {
        case "save":
            guard let text = data["content"] as? String, let name = data["name"] as? String else {return}
            let panel = NSSavePanel()
            panel.nameFieldStringValue = (name as NSString).lastPathComponent
            panel.beginSheetModal(for: window) { [weak self] result in
                guard result == .OK, let url = panel.url else {return}
                do { try text.write(to: url, atomically: true, encoding: .utf8); self?.send("save","Saved "+url.lastPathComponent) }
                catch { self?.send("save",error.localizedDescription) }
            }
        case "scan":
            expected = data["id"] as? String ?? ""
            if central == nil { central = CBCentralManager(delegate: self, queue: .main) }
            else if let manager = central { centralManagerDidUpdateState(manager) }
        case "read":
            guard let device = reader, let ch = characteristic, var off = (data["offset"] as? NSNumber)?.uint32Value.littleEndian else {
                finish("Reader disconnected.")
                return
            }
            retries = 0
            deadline(35)
            device.writeValue(Data(bytes: &off, count: 4), for: ch, type: .withResponse)
        case "stop": finish()
        default: break
        }
    }
    func deadline(_ seconds: Double) {
        timer?.invalidate()
        timer = Timer.scheduledTimer(withTimeInterval: seconds, repeats: false) { [weak self] _ in
            self?.finish("No reply yet. Wake the reader and try again.")
        }
    }
    func finish(_ error: String? = nil) {
        timer?.invalidate()
        if central?.state == .poweredOn {
            central?.stopScan()
            if let device = reader { central?.cancelPeripheralConnection(device) }
        }
        reader = nil
        characteristic = nil
        expected = nil
        if let text = error { send("error", text) }
    }
    func centralManagerDidUpdateState(_ central: CBCentralManager) {
        guard expected != nil else { return }
        if central.state == .unknown || central.state == .resetting { deadline(15);return }
        guard central.state == .poweredOn else {finish("Enable Bluetooth and allow access in System Settings.");return}
        central.scanForPeripherals(withServices: [service], options:nil)
        deadline(22)
    }
    func centralManager(_ central: CBCentralManager, didDiscover peripheral: CBPeripheral,
                        advertisementData: [String:Any], rssi RSSI: NSNumber) {
        guard let id = expected, reader == nil, id.isEmpty || id == peripheral.identifier.uuidString else {return}
        reader = peripheral
        peripheral.delegate = self
        central.stopScan()
        deadline(25)
        central.connect(peripheral, options: nil)
    }
    func centralManager(_ central: CBCentralManager, didConnect peripheral: CBPeripheral) {
        if peripheral === reader { peripheral.discoverServices([service]) }
    }
    func centralManager(_ central: CBCentralManager, didFailToConnect peripheral: CBPeripheral, error: Error?) {
        if peripheral === reader {finish(error?.localizedDescription ?? "Connection failed.")}
    }
    func centralManager(_ central: CBCentralManager, didDisconnectPeripheral peripheral: CBPeripheral, error: Error?) {
        if peripheral === reader {finish("Reader disconnected. The next connection resumes from the last saved record.")}
    }
    func peripheral(_ peripheral: CBPeripheral, didDiscoverServices error: Error?) {
        guard peripheral === reader else {return}
        guard let target = peripheral.services?.first(where: {$0.uuid == service}) else {finish("Reading service unavailable.");return}
        peripheral.discoverCharacteristics([channel],for:target)
    }
    func peripheral(_ peripheral: CBPeripheral, didDiscoverCharacteristicsFor service: CBService, error: Error?) {
        guard peripheral === reader else {return}
        guard let ch = service.characteristics?.first(where: {$0.uuid == channel}) else {finish("Please check the companion firmware.");return}
        characteristic = ch
        send("connected", peripheral.identifier.uuidString)
    }
    func peripheral(_ peripheral: CBPeripheral, didWriteValueFor ch: CBCharacteristic, error: Error?) {
        guard peripheral === reader else {return}
        if let e = error {finish(e.localizedDescription);return}
        peripheral.readValue(for: ch)
    }
    func peripheral(_ peripheral: CBPeripheral, didUpdateValueFor ch: CBCharacteristic, error: Error?) {
        guard peripheral === reader else {return}
        guard error == nil, let bytes = ch.value else {finish(error?.localizedDescription ?? "Reader unavailable.");return}
        if bytes == Data("wait".utf8), retries < 80 {
            retries += 1
            DispatchQueue.main.asyncAfter(deadline:.now()+0.06) { [weak self] in
                if let owner = self, peripheral === owner.reader {peripheral.readValue(for: ch)}
            }
            return
        }
        send("data", bytes.base64EncodedString())
    }
}
if CommandLine.arguments.contains("--self-test") {
    let client = Reader()
    precondition(client.service != client.channel)
    precondition(client.dictionaryDigest.count == 64)
    precondition(client.verified(URL(fileURLWithPath: CommandLine.arguments[0])) == nil)
    print("Mac client launch and dictionary rejection check passed")
    exit(0)
}
let application = NSApplication.shared
let owner = Reader()
application.setActivationPolicy(.regular)
application.delegate = owner
application.run()
