use w12_security::{PrivacyPolicy, Sandbox, Verdict};

fn main() {
    let mut policy = PrivacyPolicy::privacy_by_default();
    println!("telemetry enabled: {}", policy.telemetry_enabled());

    if let Err(reason) = policy.enable_telemetry() {
        println!("telemetry request rejected: {reason}");
    }

    let mut sandbox = Sandbox::new();
    sandbox.register("editor", &[w12_security::Capability::FilesystemRead]);

    match sandbox.check("editor", w12_security::Capability::Camera) {
        Verdict::Allow => println!("camera: allowed"),
        Verdict::AskOnce => {
            println!("camera: not granted, asking once");
            sandbox.grant("editor", w12_security::Capability::Camera);
        }
        Verdict::Deny => println!("camera: denied"),
    }
}
