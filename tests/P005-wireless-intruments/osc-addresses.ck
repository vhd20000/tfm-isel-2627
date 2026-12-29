public class OscAddresses {
    // Address list
    "/slider" => static string SLIDER;
    "/_pedal" => static string PEDAL;
    "/instrument/gy85" => static string GY85;
    "/gy85v2" => static string GY85_V2;

    fun static string[] getAllAddresses() {
        string addresses[4];
        SLIDER => addresses[0];
        PEDAL => addresses[1];
        GY85 => addresses[2];
        GY85_V2 => addresses[3];
        return addresses;
    }
}
