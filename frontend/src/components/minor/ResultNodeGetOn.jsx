export default function ResultNodeGetOn({ resultEntry }) {
    // we use substr to display only the hour, without the day count
    return (
        <li className="result-node-get-on">
            <p>
                <strong>[{resultEntry.time.substr(4)}] </strong>
                Get on {resultEntry.route_name} at {resultEntry.stop_name}
            </p>
        </li>
    )

}