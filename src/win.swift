import CoreGraphics
let p = Int(CommandLine.arguments[1]) ?? 0
for w in (CGWindowListCopyWindowInfo([.optionAll], kCGNullWindowID) as? [[String: Any]]) ?? [] where w["kCGWindowOwnerPID"] as? Int == p {
    let b = w["kCGWindowBounds"] as! [String: Any]; print(w["kCGWindowNumber"]!, Int(b["Width"] as! Double), Int(b["Height"] as! Double), (w["kCGWindowIsOnscreen"] as? Bool ?? false) ? "on" : "off", "layer", w["kCGWindowLayer"]!) }
