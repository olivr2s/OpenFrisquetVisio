"""Préparer les méthodes Connect partagées par les scénarios natifs."""

from cooperative_radio_fixture import ROOT, FIXTURE, extract, stripped, write_radio_fixture
import subprocess


def run_connect_fixture(directory, scenario, extra_methods=(), services=False):
    write_radio_fixture(directory, full_types=True)
    (directory / "connect-declarations.inc").write_text(
        stripped(ROOT / "src/Frisquet/RadioSchedule.h")
    )
    (directory / "connect-class.inc").write_text(
        stripped(ROOT / "src/Frisquet/Connect.h").replace("private:", "public:")
    )
    source = (ROOT / "src/Frisquet/Connect.cpp").read_text()
    source += "\n" + (ROOT / "src/Frisquet/ConnectZ1Fix.cpp").read_text()
    signatures = (
        "bool Connect::setVersionFirmware(",
        "Connect::Z1FixContext Connect::z1FixContext(",
        "bool Connect::rememberZ1FixFirmware(",
        "Connect::Z1FixStatus Connect::z1FixStatus(",
        "void Connect::updateZ1Fix(",
        "void Connect::updateZ1FixClock(",
        "bool Connect::z1FixCommandePrioritaire(",
        "void Connect::diagnoseZ1Fix(",
        "bool Connect::applyZ1FixDeparture(",
        "void Connect::applyZ1FixCdc(",
        "void Connect::reportZ1FixAge(",
        "void Connect::abandonZ1Fix(",
        "void Connect::pollZ1Fix(",
        "void Connect::startZ1Fix(",
        "bool Connect::applyInformation(",
        "bool Connect::applyBoilerStatus(",
        "bool Connect::applyConsumption(",
        "bool Connect::applyEcs(",
        "bool Connect::setConsommationAnnuelle(",
        "void Connect::setTemperatureExterieure(",
        "void Connect::setTemperatureECS(",
        "void Connect::setTemperatureCDC(",
        "void Connect::setPression(",
        "Connect::MODE_ECS Connect::getModeECS(",
        "bool Connect::setModeECS(MODE_ECS",
        "bool Connect::setModeECS(const String&",
        "void Connect::setModeECSFromRaw(",
    )
    (directory / "connect-methods.inc").write_text(
        extract(source, "struct ConsommationMensuelle {") + ";\n"
        + "\n\n".join(extract(source, s) for s in (*signatures, *extra_methods))
    )
    if services:
        (directory / "services-methods.inc").write_text("\n\n".join(
            extract((ROOT / path).read_text(), signature)
            for path, signature in (
                ("src/FrisquetManager.cpp", "void FrisquetManager::loop()"),
                ("src/App.cpp", "void App::loop()"),
            )
        ))
    binary = directory / "test"
    subprocess.run([
        "c++", "-std=c++17", "-Wall", "-Wextra", "-Werror",
        "-Wno-unused-parameter", "-Wno-unused-variable", "-Wno-misleading-indentation",
        "-fsanitize=address,undefined", "-fno-omit-frame-pointer",
        "-I", str(directory), "-I", str(FIXTURE), "-I", str(ROOT / "src"),
        str(FIXTURE / scenario), "-o", str(binary),
    ], check=True)
    subprocess.run([str(binary)], check=True)
