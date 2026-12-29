export default function ResultNodeGetOff({ resultEntry }) {
    return (
        // we use substr to display only the hour, without the day count
        <li className="result-node-get-off">
            <p>
                <strong>[{resultEntry.time.substr(4)}] </strong>
                Get off {resultEntry.route_name} at {resultEntry.stop_name}
            </p>
        </li>
    )

}